/*-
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
 * lib/msun/src/s_remquol.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as remquol.c: the unions are the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; the types manl_t and manh_t are ldbl_manl_t and
 * ldbl_manh_t of libpok/libm/<arch>/_fpmath.h, and the macros SET_NBIT and
 * HFRAC_BITS, whose values depend on the format, LDBL_SET_NBIT and
 * LDBL_HFRAC_BITS there; BIAS is LDBL_EXP_BIAS and MANL_SHIFT LDBL_MANL_SHIFT
 * of math_private.h; the NaN of an invalid argument is (x*y)/(x*y), as remquo()
 * makes it, instead of nan_mix_op(); the quotient q is a uint32_t, as in
 * s_remquo.c, so that the bits shifted out of it are dropped (shifting them out
 * of an int is undefined), and its last 31 bits are converted to int when they
 * are stored; the alias of the binary128 name (__weak_reference), which libpok
 * doesn't have, is left out; the file and the function have Doxygen headers,
 * with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * Return the IEEE remainder and set *quo to the last n bits of the
 * quotient, rounded to the nearest integer.  We choose n=31 because
 * we wind up computing all the integer bits of the quotient anyway as
 * a side-effect of computing the remainder by the shift and subtract
 * method.  In practice, this is far more bits than are needed to use
 * remquo in reduction algorithms.
 *
 * Assumptions:
 * - The low part of the mantissa fits in a manl_t exactly.
 * - The high part of the mantissa fits in an int64_t with enough room
 *   for an explicit integer bit in front of the fractional bits.
 */

/**
 * @file
 * remquol() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double Zero[] = {0.0L, -0.0L};

/**
 * @funcname remquol
 *
 * @description
 * Computes the remainder of x divided by y as remainderl() does, x minus y
 * times the integer nearest to x/y, and stores the last 31 bits of the
 * magnitude of that integer, with the sign of x/y, at quo (C standard): it
 * divides the significands by shifts and subtractions, as fmodl() does,
 * counting the bits of the quotient, then rounds the quotient to the nearest
 * integer. FreeBSD notes that 31 bits are far more than the reductions that use
 * remquo() need.
 *
 * @params
 * @table
 * @row{x, long double, [in] The dividend.}
 * @row{y, long double, [in] The divisor.}
 * @row{quo, int *, [out] Where the last 31 bits of the quotient are stored,
 *   with the sign of x/y.}
 * @endtable
 *
 * @return The remainder of x divided by y, or a NaN.
 *
 * @globals
 * @table
 * @row{Zero, const long double[2], 0 and -0, chosen by the sign of @p x}
 * @endtable
 *
 * @locals
 * @table
 * @row{ux, ieee_l2bits_t, @p x and its fields, then the result}
 * @row{uy, ieee_l2bits_t, @p y and its fields}
 * @row{hx, int64_t, The upper bits of the significand of @p x with its leading
 *   bit, then of the remainder}
 * @row{hz, int64_t, The difference of the upper bits, with a borrow}
 * @row{hy, ldbl_manh_t, The upper bits of the significand of @p y with its
 *   leading bit}
 * @row{lx, ldbl_manl_t, The lower bits of the significand of @p x, then of the
 *   remainder}
 * @row{ly, ldbl_manl_t, The lower bits of the significand of @p y}
 * @row{lz, ldbl_manl_t, The difference of the lower bits}
 * @row{ix, int, The exponent of @p x}
 * @row{iy, int, The exponent of @p y, then of the remainder}
 * @row{n, int, The number of bits of the quotient left to compute}
 * @row{sx, int, The sign bit of @p x}
 * @row{sxy, int, The sign bit of @p x/y: 1 if the signs differ}
 * @row{q, uint32_t, The bits of the quotient}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_REMQUOL_REMQUOL_01}: If @p x is finite and not zero and
 *   @p y is finite and not zero, @p remquol() shall return @p x minus n times
 *   @p y, exactly, with n the integer nearest to the quotient of @p x by @p y
 *   (halfway cases to the even integer), as 0 with the sign of @p x if it is
 *   zero, and store at @p quo the magnitude of n modulo 2 raised to the power
 *   31, negated if @p x and @p y have different signs.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOL_REMQUOL_01, LLRQ_LIBM_REMQUOL_REMQUOL_03,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_04, LLRQ_LIBM_REMQUOL_REMQUOL_05,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_06, LLRQ_LIBM_REMQUOL_REMQUOL_07,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_08, LLRQ_LIBM_REMQUOL_REMQUOL_09,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_10, LLRQ_LIBM_REMQUOL_REMQUOL_11,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_12, LLRQ_LIBM_REMQUOL_REMQUOL_13,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_14, LLRQ_LIBM_REMQUOL_REMQUOL_15,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_16, LLRQ_LIBM_REMQUOL_REMQUOL_17,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_18, LLRQ_LIBM_REMQUOL_REMQUOL_19,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_20, LLRQ_LIBM_REMQUOL_REMQUOL_21,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_22, LLRQ_LIBM_REMQUOL_REMQUOL_23,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_24, LLRQ_LIBM_REMQUOL_REMQUOL_25,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * - @hlrid{HLRQ_LIBM_REMQUOL_REMQUOL_02}: If @p x is +0 or -0 and @p y is
 *   neither zero nor a NaN, @p remquol() shall return @p x and store 0 at
 *   @p quo.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOL_REMQUOL_01, LLRQ_LIBM_REMQUOL_REMQUOL_03,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_20, LLRQ_LIBM_REMQUOL_REMQUOL_23,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * - @hlrid{HLRQ_LIBM_REMQUOL_REMQUOL_03}: If @p x is finite and @p y is an
 *   infinity, @p remquol() shall return @p x and store 0 at @p quo.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOL_REMQUOL_01, LLRQ_LIBM_REMQUOL_REMQUOL_03,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_20, LLRQ_LIBM_REMQUOL_REMQUOL_23,
 *     LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * - @hlrid{HLRQ_LIBM_REMQUOL_REMQUOL_04}: If @p x is an infinity or @p y is +0
 *   or -0, and neither is a NaN, @p remquol() shall return a NaN, raise
 *   @p{FE_INVALID} and leave the integer at @p quo as it was.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOL_REMQUOL_01, LLRQ_LIBM_REMQUOL_REMQUOL_02}
 * - @hlrid{HLRQ_LIBM_REMQUOL_REMQUOL_05}: If @p x or @p y is a NaN,
 *   @p remquol() shall return a NaN and leave the integer at @p quo as it was.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOL_REMQUOL_01, LLRQ_LIBM_REMQUOL_REMQUOL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_01}: @p remquol() shall set @p{ux.e} to
 *   @p x, @p{uy.e} to @p y, @p sx to @p{ux.bits.sign} and @p sxy to @p{sx ^
 *   uy.bits.sign}, and set @p{ux.bits.sign} and @p{uy.bits.sign} to 0.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01, HLRQ_LIBM_REMQUOL_REMQUOL_02,
 *     HLRQ_LIBM_REMQUOL_REMQUOL_03, HLRQ_LIBM_REMQUOL_REMQUOL_04,
 *     HLRQ_LIBM_REMQUOL_REMQUOL_05}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_02}: If
 *   @p{(uy.bits.exp | uy.bits.manh | uy.bits.manl)} is 0, or @p{ux.bits.exp} is
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}, or @p{uy.bits.exp} is @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} and @p{((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl)} is not 0
 *   (@p y is zero, @p x is not finite or @p y is a NaN), @p remquol() shall
 *   return @p{(x * y) / (x * y)}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_04, HLRQ_LIBM_REMQUOL_REMQUOL_05}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_03}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p{ux.bits.exp} is less than @p{uy.bits.exp}, or equal
 *   to it with @p{ux.bits.manh} less than @p{uy.bits.manh}, or with both equal
 *   and @p{ux.bits.manl} less than @p{uy.bits.manl} (the magnitude of @p x is
 *   less than that of @p y), @p remquol() shall set @p q to 0 and go to the
 *   label @p{fixup}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01, HLRQ_LIBM_REMQUOL_REMQUOL_02,
 *     HLRQ_LIBM_REMQUOL_REMQUOL_03}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_04}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p{ux.bits.exp}, @p{ux.bits.manh} and @p{ux.bits.manl}
 *   are equal to @p{uy.bits.exp}, @p{uy.bits.manh} and @p{uy.bits.manl} (the
 *   magnitudes are equal), and @p sxy is not 0, @p remquol() shall store -1 at
 *   @p quo and return @p{Zero[sx]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_05}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{ux.bits.exp} is 0 (@p x is subnormal), @p remquol() shall multiply
 *   @p{ux.e} by @p{0x1.0p512} and set @p ix to @p{ux.bits.exp -
 *   (LDBL_EXP_BIAS + 512)}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_06}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{ux.bits.exp} is not 0, @p remquol() shall set @p ix to @p{ux.bits.exp -
 *   LDBL_EXP_BIAS}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_07}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{uy.bits.exp} is 0 (@p y is subnormal), @p remquol() shall multiply
 *   @p{uy.e} by @p{0x1.0p512} and set @p iy to @p{uy.bits.exp -
 *   (LDBL_EXP_BIAS + 512)}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_08}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{uy.bits.exp} is not 0, @p remquol() shall set @p iy to @p{uy.bits.exp -
 *   LDBL_EXP_BIAS}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_09}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN,
 *   @p remquol() shall set @p hx to @p{LDBL_SET_NBIT(ux.bits.manh)}, @p hy to
 *   @p{LDBL_SET_NBIT(uy.bits.manh)}, @p lx to @p{ux.bits.manl}, @p ly to
 *   @p{uy.bits.manl}, @p n to @p{ix - iy} and @p q to 0 and run a loop @p{ix -
 *   iy} times, each pass setting @p hz to @p{hx - hy} and @p lz to @p{lx - ly}
 *   and ending with @p q shifted left by 1 bit.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_10}: If and only if, in a pass of the loop
 *   of LLR 9, @p lx is less than @p ly, @p remquol() shall subtract 1 from
 *   @p hz.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_11}: If, in a pass of the loop of LLR 9,
 *   @p hz is less than 0, @p remquol() shall set @p hx to
 *   @p{hx + hx + (lx >> LDBL_MANL_SHIFT)} and @p lx to @p{lx + lx}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_12}: If, in a pass of the loop of LLR 9,
 *   @p hz is not less than 0, @p remquol() shall set @p hx to
 *   @p{hz + hz + (lz >> LDBL_MANL_SHIFT)} and @p lx to @p{lz + lz} and
 *   increment @p q.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_13}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   the loop of LLR 9 ends, @p remquol() shall set @p hz to @p{hx - hy} and
 *   @p lz to @p{lx - ly}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_14}: If and only if the loop of LLR 9 ends
 *   and @p lx is then less than @p ly, @p remquol() shall subtract 1 from
 *   @p hz.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_15}: If and only if the loop of LLR 9 ends
 *   and @p hz is then not less than 0, @p remquol() shall set @p hx to @p hz
 *   and @p lx to @p lz and increment @p q.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_16}: If the loop of LLR 9 ends and
 *   @p{(hx | lx)} is then 0, and @p sxy is not 0, @p remquol() shall keep the
 *   last 31 bits of @p q (@p{q &= 0x7fffffff}), store @p{-(int)q} at @p quo,
 *   and return @p{Zero[sx]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_17}: If the loop of LLR 9 ends and
 *   @p{(hx | lx)} is not 0, @p remquol() shall, while @p hx is less than
 *   @p{(int64_t)(1ULL << LDBL_HFRAC_BITS)}, set @p hx to
 *   @p{hx + hx + (lx >> LDBL_MANL_SHIFT)}, @p lx to @p{lx + lx} and subtract 1
 *   from @p iy, then set @p{ux.bits.manh} to @p hx and @p{ux.bits.manl} to
 *   @p lx.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_18}: If the loop of LLR 9 ends,
 *   @p{(hx | lx)} is not 0 and @p iy is then less than @p{LDBL_MIN_EXP} (the
 *   result is subnormal), @p remquol() shall set @p{ux.bits.exp} to @p{iy +
 *   (LDBL_EXP_BIAS + 512)} and multiply @p{ux.e} by @p{0x1p-512}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_19}: If the loop of LLR 9 ends,
 *   @p{(hx | lx)} is not 0 and @p iy is then not less than @p{LDBL_MIN_EXP},
 *   @p remquol() shall set @p{ux.bits.exp} to @p{iy + LDBL_EXP_BIAS}.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_20}: If @p x and @p y are finite, @p y is
 *   not zero and either the magnitude of @p x is less than that of @p y or the
 *   loop of LLR 9 ends with @p{(hx | lx)} not 0, @p remquol() shall set @p x to
 *   @p{ux.e} and @p y to the result of @p fabsl() called once with @p y.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01, HLRQ_LIBM_REMQUOL_REMQUOL_02,
 *     HLRQ_LIBM_REMQUOL_REMQUOL_03}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_21}: If and only if, after LLR 20, @p y is
 *   less than @p{LDBL_MIN * 2} and @p{x + x} is greater than @p y, or equal to
 *   it with the last bit of @p q 1, @p remquol() shall increment @p q and
 *   subtract @p y from @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_22}: If and only if, after LLR 20, @p y is
 *   not less than @p{LDBL_MIN * 2} and @p x is greater than @p{0.5 * y}, or
 *   equal to it with the last bit of @p q 1, @p remquol() shall increment @p q
 *   and subtract @p y from @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_23}: If @p x and @p y are finite, @p y is
 *   not zero and either the magnitude of @p x is less than that of @p y or the
 *   loop of LLR 9 ends with @p{(hx | lx)} not 0, and @p sxy is not 0,
 *   @p remquol() shall then set @p{ux.e} to @p x, toggle @p{ux.bits.sign} with
 *   @p sx, set @p x to @p{ux.e}, keep the last 31 bits of @p q (@p{q &=
 *   0x7fffffff}), store @p{-(int)q} at @p quo, and return @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01, HLRQ_LIBM_REMQUOL_REMQUOL_02,
 *     HLRQ_LIBM_REMQUOL_REMQUOL_03}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_24}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p{ux.bits.exp}, @p{ux.bits.manh} and @p{ux.bits.manl}
 *   are equal to @p{uy.bits.exp}, @p{uy.bits.manh} and @p{uy.bits.manl} (the
 *   magnitudes are equal), and @p sxy is 0, @p remquol() shall store 1 at
 *   @p quo and return @p{Zero[sx]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_25}: If the loop of LLR 9 ends and
 *   @p{(hx | lx)} is then 0, and @p sxy is 0, @p remquol() shall keep the last
 *   31 bits of @p q (@p{q &= 0x7fffffff}), store @p{(int)q} at @p quo, and
 *   return @p{Zero[sx]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01}
 * - @llrid{LLRQ_LIBM_REMQUOL_REMQUOL_26}: If @p x and @p y are finite, @p y is
 *   not zero and either the magnitude of @p x is less than that of @p y or the
 *   loop of LLR 9 ends with @p{(hx | lx)} not 0, and @p sxy is 0, @p remquol()
 *   shall then set @p{ux.e} to @p x, toggle @p{ux.bits.sign} with @p sx, set
 *   @p x to @p{ux.e}, keep the last 31 bits of @p q (@p{q &= 0x7fffffff}),
 *   store @p{(int)q} at @p quo, and return @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOL_REMQUOL_01, HLRQ_LIBM_REMQUOL_REMQUOL_02,
 *     HLRQ_LIBM_REMQUOL_REMQUOL_03}
 *
 * @design
 * 1. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_01},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 2. Set @p{uy.e} to @p y. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_01},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 3. Set @p sx to @p{ux.bits.sign}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_01},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 4. Set @p sxy to @p{sx ^ uy.bits.sign}.
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_01},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 5. Set @p{ux.bits.sign} to @p 0. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_01},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 6. Set @p{uy.bits.sign} to @p 0. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_01},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 7. If @p{(uy.bits.exp | uy.bits.manh | uy.bits.manl)} is equal to @p 0, or
 *    @p{ux.bits.exp} is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}, or
 *    @p{uy.bits.exp} is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *    @p{((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_02}
 *    1. Return @p{(x * y) / (x * y)}.
 * 8. If @p{ux.bits.exp} is less than or equal to @p{uy.bits.exp}:
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *    @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24}
 *    1. If @p{ux.bits.exp} is less than @p{uy.bits.exp}, or @p{ux.bits.manh} is
 *       less than or equal to @p{uy.bits.manh} and either @p{ux.bits.manh} is
 *       less than @p{uy.bits.manh} or @p{ux.bits.manl} is less than
 *       @p{uy.bits.manl}: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_03}
 *       1. Set @p q to @p 0.
 *       2. Go to the label @p{fixup}.
 *    2. If @p{ux.bits.manh} is equal to @p{uy.bits.manh} and @p{ux.bits.manl}
 *       is equal to @p{uy.bits.manl}: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04},
 *       @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24}
 *       1. If @p sxy is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_04}
 *          1. Set @p{*quo} to @p -1.
 *       2. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_24}
 *          1. Set @p{*quo} to @p 1.
 *       3. Return @p{Zero[sx]}.
 * 9. If @p{ux.bits.exp} is equal to @p 0: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_05}
 *    1. Multiply @p{ux.e} by @p{0x1.0p512}.
 *    2. Set @p ix to @p{ux.bits.exp - (LDBL_EXP_BIAS + 512)}.
 * 10. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_06}
 *     1. Set @p ix to @p{ux.bits.exp - LDBL_EXP_BIAS}.
 * 11. If @p{uy.bits.exp} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_07}
 *     1. Multiply @p{uy.e} by @p{0x1.0p512}.
 *     2. Set @p iy to @p{uy.bits.exp - (LDBL_EXP_BIAS + 512)}.
 * 12. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_08}
 *     1. Set @p iy to @p{uy.bits.exp - LDBL_EXP_BIAS}.
 * 13. Set @p hx to @p{LDBL_SET_NBIT(ux.bits.manh)}.
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 * 14. Set @p hy to @p{LDBL_SET_NBIT(uy.bits.manh)}.
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 * 15. Set @p lx to @p{ux.bits.manl}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 * 16. Set @p ly to @p{uy.bits.manl}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 * 17. Set @p n to @p{ix - iy}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 * 18. Set @p q to @p 0. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 * 19. While @p{n--} is true: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_09}
 *     1. Set @p hz to @p{hx - hy}.
 *     2. Set @p lz to @p{lx - ly}.
 *     3. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_10}
 *        1. Subtract @p 1 from @p hz.
 *     4. If @p hz is less than @p 0: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_11}
 *        1. Set @p hx to @p{hx + hx + (lx >> LDBL_MANL_SHIFT)}.
 *        2. Set @p lx to @p{lx + lx}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_12}
 *        1. Set @p hx to @p{hz + hz + (lz >> LDBL_MANL_SHIFT)}.
 *        2. Set @p lx to @p{lz + lz}.
 *        3. Increment @p q.
 *     6. Shift @p q left by @p 1 bits.
 * 20. Set @p hz to @p{hx - hy}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13}
 * 21. Set @p lz to @p{lx - ly}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_13}
 * 22. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_14}
 *     1. Subtract @p 1 from @p hz.
 * 23. If @p hz is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_15}
 *     1. Set @p hx to @p hz.
 *     2. Set @p lx to @p lz.
 *     3. Increment @p q.
 * 24. If @p{(hx | lx)} is equal to @p 0: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16},
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25}
 *     1. Keep only the bits @p{0x7fffffff} of @p q.
 *     2. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_16}
 *        1. Set @p{*quo} to @p{-(int)q}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_25}
 *        1. Set @p{*quo} to @p{(int)q}.
 *     4. Return @p{Zero[sx]}.
 * 25. While @p hx is less than @p{(int64_t)(1ULL << LDBL_HFRAC_BITS)}:
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17}
 *     1. Set @p hx to @p{hx + hx + (lx >> LDBL_MANL_SHIFT)}.
 *     2. Set @p lx to @p{lx + lx}.
 *     3. Subtract @p 1 from @p iy.
 * 26. Set @p{ux.bits.manh} to @p hx. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17}
 * 27. Set @p{ux.bits.manl} to @p lx. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_17}
 * 28. If @p iy is less than @p{LDBL_MIN_EXP}:
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_18}
 *     1. Set @p{ux.bits.exp} to @p{iy + (LDBL_EXP_BIAS + 512)}.
 *     2. Multiply @p{ux.e} by @p{0x1p-512}.
 * 29. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_19}
 *     1. Set @p{ux.bits.exp} to @p{iy + LDBL_EXP_BIAS}.
 * 30. Label @p{fixup}: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20}
 * 31. Set @p x to @p{ux.e}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20}
 * 32. Call @p fabsl() with the argument @p y, and store the result in @p y.
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_20}
 * 33. If @p y is less than @p{LDBL_MIN * 2}:
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_21}
 *     1. If @p{x + x} is greater than @p y, or @p{x + x} is equal to @p y and
 *        @p{(q & 1)} is not equal to @p 0:
 *        1. Increment @p q.
 *        2. Subtract @p y from @p x.
 * 34. Otherwise, if @p x is greater than @p{0.5 * y}, or @p x is equal to
 *     @p{0.5 * y} and @p{(q & 1)} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_22}
 *     1. Increment @p q.
 *     2. Subtract @p y from @p x.
 * 35. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 36. Toggle the bits @p sx in @p{ux.bits.sign}.
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 37. Set @p x to @p{ux.e}. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 38. Keep only the bits @p{0x7fffffff} of @p q.
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 * 39. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23}
 *     1. Set @p{*quo} to @p{-(int)q}.
 * 40. Otherwise: @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 *     1. Set @p{*quo} to @p{(int)q}.
 * 41. Return @p x. @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_23},
 *     @llrref{LLRQ_LIBM_REMQUOL_REMQUOL_26}
 *
 * @calls
 * - fabsl()
 */
long double
remquol(long double x, long double y, int *quo)
{
	ieee_l2bits_t ux, uy;
	int64_t hx,hz;	/* We need a carry bit even if LDBL_MANH_SIZE is 32. */
	ldbl_manh_t hy;
	ldbl_manl_t lx,ly,lz;
	int ix,iy,n,sx,sxy;
	uint32_t q;

	ux.e = x;
	uy.e = y;
	sx = ux.bits.sign;
	sxy = sx ^ uy.bits.sign;
	ux.bits.sign = 0;	/* |x| */
	uy.bits.sign = 0;	/* |y| */

    /* purge off exception values */
	if((uy.bits.exp | uy.bits.manh | uy.bits.manl) == 0 || /* y=0 */
	   /* or x not finite */
	   (ux.bits.exp == LDBL_EXP_BIAS + LDBL_MAX_EXP) ||
	   (uy.bits.exp == LDBL_EXP_BIAS + LDBL_MAX_EXP &&
	    ((uy.bits.manh & ~LDBL_NBIT) |
	     uy.bits.manl) != 0)) { /* or y is NaN */
	    return (x * y) / (x * y);
	}
	if(ux.bits.exp <= uy.bits.exp) {
	    if((ux.bits.exp < uy.bits.exp) ||
	       (ux.bits.manh <= uy.bits.manh &&
		(ux.bits.manh < uy.bits.manh ||
		 ux.bits.manl < uy.bits.manl))) {
		q = 0;
		goto fixup;	/* |x|<|y| return x or x-y */
	    }
	    if(ux.bits.manh == uy.bits.manh && ux.bits.manl == uy.bits.manl) {
		if (sxy != 0) {
		    *quo = -1;
		} else {
		    *quo = 1;
		}
		return Zero[sx];	/* |x|=|y| return x*0*/
	    }
	}

    /* determine ix = ilogb(x) */
	if(ux.bits.exp == 0) {	/* subnormal x */
	    ux.e *= 0x1.0p512;
	    ix = ux.bits.exp - (LDBL_EXP_BIAS + 512);
	} else {
	    ix = ux.bits.exp - LDBL_EXP_BIAS;
	}

    /* determine iy = ilogb(y) */
	if(uy.bits.exp == 0) {	/* subnormal y */
	    uy.e *= 0x1.0p512;
	    iy = uy.bits.exp - (LDBL_EXP_BIAS + 512);
	} else {
	    iy = uy.bits.exp - LDBL_EXP_BIAS;
	}

    /* set up {hx,lx}, {hy,ly} and align y to x */
	hx = LDBL_SET_NBIT(ux.bits.manh);
	hy = LDBL_SET_NBIT(uy.bits.manh);
	lx = ux.bits.manl;
	ly = uy.bits.manl;

    /* fix point fmod */
	n = ix - iy;
	q = 0;
	while(n--) {
	    hz = hx - hy;lz = lx - ly;
	    if(lx < ly) {
		hz -= 1;
	    }
	    if(hz < 0){hx = hx + hx + (lx >> LDBL_MANL_SHIFT); lx = lx + lx;}
	    else {hx = hz + hz + (lz >> LDBL_MANL_SHIFT); lx = lz + lz; q++;}
	    q <<= 1;
	}
	hz = hx - hy;lz = lx - ly;
	if(lx < ly) {
	    hz -= 1;
	}
	if(hz >= 0) {hx = hz;lx = lz;q++;}

    /* convert back to floating value and restore the sign */
	if((hx | lx) == 0) {			/* return sign(x)*0 */
	    q &= 0x7fffffff;
	    if (sxy != 0) {
		*quo = -(int)q;
	    } else {
		*quo = (int)q;
	    }
	    return Zero[sx];
	}
	while(hx < (int64_t)(1ULL << LDBL_HFRAC_BITS)) { /* normalize x */
	    hx = hx + hx + (lx >> LDBL_MANL_SHIFT); lx = lx + lx;
	    iy -= 1;
	}
	ux.bits.manh = hx; /* The integer bit is truncated here if needed. */
	ux.bits.manl = lx;
	if (iy < LDBL_MIN_EXP) {
	    ux.bits.exp = iy + (LDBL_EXP_BIAS + 512);
	    ux.e *= 0x1p-512;
	} else {
	    ux.bits.exp = iy + LDBL_EXP_BIAS;
	}
fixup:
	x = ux.e;		/* |x| */
	y = fabsl(y);
	if (y < LDBL_MIN * 2) {
	    if (x + x > y || (x + x == y && (q & 1))) {
		q++;
		x -= y;
	    }
	} else if (x > 0.5 * y || (x == 0.5 * y && (q & 1))) {
	    q++;
	    x -= y;
	}
	ux.e = x;
	ux.bits.sign ^= sx;
	x = ux.e;
	q &= 0x7fffffff;
	if (sxy != 0) {
	    *quo = -(int)q;
	} else {
	    *quo = (int)q;
	}
	return x;
}
