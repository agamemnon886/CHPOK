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
 * Modified by Kirill Brazhnikov, 2026-12-23: ported from FreeBSD
 * lib/msun/src/e_lgammal.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as lgammal.c, shared by the two long double formats: lgammal_r(),
 * which libpok doesn't have, is __ieee754_lgammal_r() of
 * libpok/libm/ld80/lgammal_r.c and ld128/lgammal_r.c, declared in
 * math_private.h, and signgam is declared in <math.h>, where FreeBSD declared
 * it in the file; the alias of the binary128 name (__weak_reference), which
 * libpok doesn't have, is left out; the file and the function have Doxygen
 * headers, with their requirements.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * lgammal() of libm, for both long double formats (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include "math_private.h"

/**
 * @funcname lgammal
 *
 * @description
 * Computes the natural logarithm of the magnitude of the gamma function of x
 * and stores the sign of the gamma function in @p{signgam} (C standard), for
 * both long double formats: the wrapper of @p{__ieee754_lgammal_r()}.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The natural logarithm of the magnitude of the gamma function of x.
 *
 * @globals
 * @table
 * @row{signgam, int, The sign of the gamma function of the argument of the last
 *   call: 1 or -1.}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_01}: If @p x is positive and finite, and
 *   the natural logarithm of the magnitude of the gamma function of @p x is not
 *   greater than the largest finite long double, @p lgammal() shall return that
 *   logarithm within 3 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_02}: If @p x is 1 or 2, @p lgammal() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_03}: If @p x is +0, -0 or a negative
 *   integer, @p lgammal() shall return @p{HUGE_VALL} and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_04}: If @p x is an infinity, @p lgammal()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_05}: If @p x is a NaN, @p lgammal() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_06}: If @p x is finite and the natural
 *   logarithm of the magnitude of the gamma function of @p x is greater than
 *   the largest finite long double, @p lgammal() shall return @p{HUGE_VALL} and
 *   raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_07}: If @p x is +0, positive, an infinity,
 *   a NaN, a negative integer, or negative with a positive gamma function,
 *   @p lgammal() shall store 1 in @p{signgam}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_08}: If @p x is -0, or negative, not an
 *   integer and with a negative gamma function, @p lgammal() shall store -1 in
 *   @p{signgam}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 * - @hlrid{HLRQ_LIBM_LGAMMAL_LGAMMAL_09}: If @p x is negative, finite and not
 *   an integer, @p lgammal() shall return the natural logarithm of the
 *   magnitude of the gamma function of @p x with an error not greater than 4
 *   ulp of the largest of 1, the magnitude of that logarithm and the magnitude
 *   of the natural logarithm of the magnitude of the gamma function of @p{-x},
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}: @p lgammal() shall call
 *   @p{__ieee754_lgammal_r()} once with @p x and the address of @p{signgam},
 *   and return its result.
 *   @traced_from{HLRQ_LIBM_LGAMMAL_LGAMMAL_01, HLRQ_LIBM_LGAMMAL_LGAMMAL_02,
 *     HLRQ_LIBM_LGAMMAL_LGAMMAL_03, HLRQ_LIBM_LGAMMAL_LGAMMAL_04,
 *     HLRQ_LIBM_LGAMMAL_LGAMMAL_05, HLRQ_LIBM_LGAMMAL_LGAMMAL_06,
 *     HLRQ_LIBM_LGAMMAL_LGAMMAL_07, HLRQ_LIBM_LGAMMAL_LGAMMAL_08,
 *     HLRQ_LIBM_LGAMMAL_LGAMMAL_09}
 *
 * @design
 * 1. Call @p{__ieee754_lgammal_r()} with the arguments @p x and the address of
 *    @p{signgam}, and return its result. @llrref{LLRQ_LIBM_LGAMMAL_LGAMMAL_01}
 *
 * @calls
 * - `__ieee754_lgammal_r()`
 */
long double
lgammal(long double x)
{
	return __ieee754_lgammal_r(x,&signgam);
}
