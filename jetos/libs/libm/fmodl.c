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
 * lib/msun/src/e_fmodl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as fmodl.c: the unions are the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * the types manl_t and manh_t are ldbl_manl_t and ldbl_manh_t of
 * libpok/libm/<arch>/_fpmath.h, and the macros SET_NBIT and HFRAC_BITS, whose
 * values depend on the format, LDBL_SET_NBIT and LDBL_HFRAC_BITS there; BIAS is
 * LDBL_EXP_BIAS and MANL_SHIFT LDBL_MANL_SHIFT of math_private.h; the NaN of an
 * invalid argument is (x*y)/(x*y), as remquo() makes it, instead of
 * nan_mix_op(); the negative constant is 0.0L, not 0.0 (the zero of the type);
 * the alias of the binary128 name (__weak_reference), which libpok doesn't
 * have, is left out; the file and the function have Doxygen headers, with their
 * requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * fmodl(x,y)
 * Return x mod y in exact arithmetic
 * Method: shift and subtract
 *
 * Assumptions:
 * - The low part of the mantissa fits in a manl_t exactly.
 * - The high part of the mantissa fits in an int64_t with enough room
 *   for an explicit integer bit in front of the fractional bits.
 */

/**
 * @file
 * fmodl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double one = 1.0L, Zero[] = {0.0L, -0.0L};

/**
 * @funcname fmodl
 *
 * @description
 * Computes the remainder of x divided by y, x minus y times the quotient
 * truncated toward zero, exactly (C standard): it handles a zero y, an infinite
 * x and NaNs first, returns x when its magnitude is less than that of y, then
 * divides the significands by shifts and subtractions, one bit of the quotient
 * a pass, and normalizes the remainder, with the sign of x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The dividend.}
 * @row{y, long double, [in] The divisor.}
 * @endtable
 *
 * @return The remainder of x divided by y, with the sign of x, or a NaN.
 *
 * @globals
 * @table
 * @row{one, const long double, 1, by which the result is multiplied}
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
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMODL_FMODL_01}: If @p x is finite and not zero and @p y
 *   is finite and not zero, @p fmodl() shall return @p x minus n times @p y,
 *   exactly, with n the quotient of @p x by @p y truncated toward zero.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_FMODL_FMODL_01, LLRQ_LIBM_FMODL_FMODL_03,
 *     LLRQ_LIBM_FMODL_FMODL_04, LLRQ_LIBM_FMODL_FMODL_05,
 *     LLRQ_LIBM_FMODL_FMODL_06, LLRQ_LIBM_FMODL_FMODL_07,
 *     LLRQ_LIBM_FMODL_FMODL_08, LLRQ_LIBM_FMODL_FMODL_09,
 *     LLRQ_LIBM_FMODL_FMODL_10, LLRQ_LIBM_FMODL_FMODL_11,
 *     LLRQ_LIBM_FMODL_FMODL_12, LLRQ_LIBM_FMODL_FMODL_13,
 *     LLRQ_LIBM_FMODL_FMODL_14, LLRQ_LIBM_FMODL_FMODL_15,
 *     LLRQ_LIBM_FMODL_FMODL_16, LLRQ_LIBM_FMODL_FMODL_17,
 *     LLRQ_LIBM_FMODL_FMODL_18, LLRQ_LIBM_FMODL_FMODL_19,
 *     LLRQ_LIBM_FMODL_FMODL_20, LLRQ_LIBM_FMODL_FMODL_21}
 * - @hlrid{HLRQ_LIBM_FMODL_FMODL_02}: If @p x is +0 or -0 and @p y is neither
 *   zero nor a NaN, @p fmodl() shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_FMODL_FMODL_01, LLRQ_LIBM_FMODL_FMODL_03}
 * - @hlrid{HLRQ_LIBM_FMODL_FMODL_03}: If @p x is finite and @p y is an
 *   infinity, @p fmodl() shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_FMODL_FMODL_01, LLRQ_LIBM_FMODL_FMODL_03}
 * - @hlrid{HLRQ_LIBM_FMODL_FMODL_04}: If @p x is an infinity or @p y is +0 or
 *   -0, and neither is a NaN, @p fmodl() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_FMODL_FMODL_01, LLRQ_LIBM_FMODL_FMODL_02}
 * - @hlrid{HLRQ_LIBM_FMODL_FMODL_05}: If @p x or @p y is a NaN, @p fmodl()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_FMODL_FMODL_01, LLRQ_LIBM_FMODL_FMODL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_01}: @p fmodl() shall set @p{ux.e} to @p x,
 *   @p{uy.e} to @p y and @p sx to @p{ux.bits.sign}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01, HLRQ_LIBM_FMODL_FMODL_02,
 *     HLRQ_LIBM_FMODL_FMODL_03, HLRQ_LIBM_FMODL_FMODL_04,
 *     HLRQ_LIBM_FMODL_FMODL_05}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_02}: If
 *   @p{(uy.bits.exp | uy.bits.manh | uy.bits.manl)} is 0, or @p{ux.bits.exp} is
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}, or @p{uy.bits.exp} is @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} and @p{((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl)} is not 0
 *   (@p y is zero, @p x is not finite or @p y is a NaN), @p fmodl() shall
 *   return @p{(x * y) / (x * y)}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_04, HLRQ_LIBM_FMODL_FMODL_05}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_03}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p{ux.bits.exp} is less than @p{uy.bits.exp}, or equal
 *   to it with @p{ux.bits.manh} less than @p{uy.bits.manh}, or with both equal
 *   and @p{ux.bits.manl} less than @p{uy.bits.manl} (the magnitude of @p x is
 *   less than that of @p y), @p fmodl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01, HLRQ_LIBM_FMODL_FMODL_02,
 *     HLRQ_LIBM_FMODL_FMODL_03}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_04}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p{ux.bits.exp}, @p{ux.bits.manh} and @p{ux.bits.manl}
 *   are equal to @p{uy.bits.exp}, @p{uy.bits.manh} and @p{uy.bits.manl} (the
 *   magnitudes are equal), @p fmodl() shall return @p{Zero[sx]}, 0 with the
 *   sign of @p x.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_05}: If the magnitude of @p x is greater than
 *   that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{ux.bits.exp} is 0 (@p x is subnormal), @p fmodl() shall multiply
 *   @p{ux.e} by @p{0x1.0p512} and set @p ix to @p{ux.bits.exp -
 *   (LDBL_EXP_BIAS + 512)}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_06}: If the magnitude of @p x is greater than
 *   that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{ux.bits.exp} is not 0, @p fmodl() shall set @p ix to @p{ux.bits.exp -
 *   LDBL_EXP_BIAS}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_07}: If the magnitude of @p x is greater than
 *   that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{uy.bits.exp} is 0 (@p y is subnormal), @p fmodl() shall multiply
 *   @p{uy.e} by @p{0x1.0p512} and set @p iy to @p{uy.bits.exp -
 *   (LDBL_EXP_BIAS + 512)}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_08}: If the magnitude of @p x is greater than
 *   that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p{uy.bits.exp} is not 0, @p fmodl() shall set @p iy to @p{uy.bits.exp -
 *   LDBL_EXP_BIAS}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_09}: If the magnitude of @p x is greater than
 *   that of @p y, @p x being finite and @p y neither zero nor a NaN, @p fmodl()
 *   shall set @p hx to @p{LDBL_SET_NBIT(ux.bits.manh)}, @p hy to
 *   @p{LDBL_SET_NBIT(uy.bits.manh)}, @p lx to @p{ux.bits.manl}, @p ly to
 *   @p{uy.bits.manl}, @p n to @p{ix - iy} and run a loop @p{ix - iy} times,
 *   each pass setting @p hz to @p{hx - hy} and @p lz to @p{lx - ly}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_10}: If and only if, in a pass of the loop of
 *   LLR 9, @p lx is less than @p ly, @p fmodl() shall subtract 1 from @p hz.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_11}: If, in a pass of the loop of LLR 9, @p hz
 *   is less than 0, @p fmodl() shall set @p hx to
 *   @p{hx + hx + (lx >> LDBL_MANL_SHIFT)} and @p lx to @p{lx + lx}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_12}: If, in a pass of the loop of LLR 9, @p hz
 *   is not less than 0 and @p{(hz | lz)} is 0, @p fmodl() shall return
 *   @p{Zero[sx]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_13}: If, in a pass of the loop of LLR 9, @p hz
 *   is not less than 0 and @p{(hz | lz)} is not 0, @p fmodl() shall set @p hx
 *   to @p{hz + hz + (lz >> LDBL_MANL_SHIFT)} and @p lx to @p{lz + lz}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_14}: If the magnitude of @p x is greater than
 *   that of @p y, @p x being finite and @p y neither zero nor a NaN and the
 *   loop of LLR 9 ends, @p fmodl() shall set @p hz to @p{hx - hy} and @p lz to
 *   @p{lx - ly}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_15}: If and only if the loop of LLR 9 ends and
 *   @p lx is then less than @p ly, @p fmodl() shall subtract 1 from @p hz.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_16}: If and only if the loop of LLR 9 ends and
 *   @p hz is then not less than 0, @p fmodl() shall set @p hx to @p hz and
 *   @p lx to @p lz.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_17}: If the loop of LLR 9 ends and @p{(hx |
 *   lx)} is then 0, @p fmodl() shall return @p{Zero[sx]}, 0 with the sign of
 *   @p x.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_18}: If the loop of LLR 9 ends and @p{(hx |
 *   lx)} is not 0, @p fmodl() shall, while @p hx is less than
 *   @p{(int64_t)(1ULL << LDBL_HFRAC_BITS)}, set @p hx to @p{hx + hx + (lx >>
 *   LDBL_MANL_SHIFT)}, @p lx to @p{lx + lx} and subtract 1 from @p iy, then set
 *   @p{ux.bits.manh} to @p hx and @p{ux.bits.manl} to @p lx.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_19}: If the loop of LLR 9 ends, @p{(hx | lx)}
 *   is not 0 and @p iy is then less than @p{LDBL_MIN_EXP} (the result is
 *   subnormal), @p fmodl() shall set @p{ux.bits.exp} to @p{iy +
 *   (LDBL_EXP_BIAS + 512)} and multiply @p{ux.e} by @p{0x1p-512}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_20}: If the loop of LLR 9 ends, @p{(hx | lx)}
 *   is not 0 and @p iy is then not less than @p{LDBL_MIN_EXP}, @p fmodl() shall
 *   set @p{ux.bits.exp} to @p{iy + LDBL_EXP_BIAS}.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 * - @llrid{LLRQ_LIBM_FMODL_FMODL_21}: If the loop of LLR 9 ends and @p{(hx |
 *   lx)} is not 0, @p fmodl() shall set @p x to @p{ux.e * one} and return @p x.
 *   @traced_from{HLRQ_LIBM_FMODL_FMODL_01}
 *
 * @design
 * 1. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_FMODL_FMODL_01},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_02}, @llrref{LLRQ_LIBM_FMODL_FMODL_03},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_04}, @llrref{LLRQ_LIBM_FMODL_FMODL_05},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_06}, @llrref{LLRQ_LIBM_FMODL_FMODL_07},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_08}, @llrref{LLRQ_LIBM_FMODL_FMODL_09},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_10}, @llrref{LLRQ_LIBM_FMODL_FMODL_11},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_12}, @llrref{LLRQ_LIBM_FMODL_FMODL_13},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_14}, @llrref{LLRQ_LIBM_FMODL_FMODL_15},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_16}, @llrref{LLRQ_LIBM_FMODL_FMODL_17},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_18}, @llrref{LLRQ_LIBM_FMODL_FMODL_19},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_20}, @llrref{LLRQ_LIBM_FMODL_FMODL_21}
 * 2. Set @p{uy.e} to @p y. @llrref{LLRQ_LIBM_FMODL_FMODL_01},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_02}, @llrref{LLRQ_LIBM_FMODL_FMODL_03},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_04}, @llrref{LLRQ_LIBM_FMODL_FMODL_05},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_06}, @llrref{LLRQ_LIBM_FMODL_FMODL_07},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_08}, @llrref{LLRQ_LIBM_FMODL_FMODL_09},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_10}, @llrref{LLRQ_LIBM_FMODL_FMODL_11},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_12}, @llrref{LLRQ_LIBM_FMODL_FMODL_13},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_14}, @llrref{LLRQ_LIBM_FMODL_FMODL_15},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_16}, @llrref{LLRQ_LIBM_FMODL_FMODL_17},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_18}, @llrref{LLRQ_LIBM_FMODL_FMODL_19},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_20}, @llrref{LLRQ_LIBM_FMODL_FMODL_21}
 * 3. Set @p sx to @p{ux.bits.sign}. @llrref{LLRQ_LIBM_FMODL_FMODL_01},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_02}, @llrref{LLRQ_LIBM_FMODL_FMODL_03},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_04}, @llrref{LLRQ_LIBM_FMODL_FMODL_05},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_06}, @llrref{LLRQ_LIBM_FMODL_FMODL_07},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_08}, @llrref{LLRQ_LIBM_FMODL_FMODL_09},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_10}, @llrref{LLRQ_LIBM_FMODL_FMODL_11},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_12}, @llrref{LLRQ_LIBM_FMODL_FMODL_13},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_14}, @llrref{LLRQ_LIBM_FMODL_FMODL_15},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_16}, @llrref{LLRQ_LIBM_FMODL_FMODL_17},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_18}, @llrref{LLRQ_LIBM_FMODL_FMODL_19},
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_20}, @llrref{LLRQ_LIBM_FMODL_FMODL_21}
 * 4. If @p{(uy.bits.exp | uy.bits.manh | uy.bits.manl)} is equal to @p 0, or
 *    @p{ux.bits.exp} is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}, or
 *    @p{uy.bits.exp} is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *    @p{((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_02}
 *    1. Return @p{(x * y) / (x * y)}.
 * 5. If @p{ux.bits.exp} is less than or equal to @p{uy.bits.exp}:
 *    @llrref{LLRQ_LIBM_FMODL_FMODL_03}, @llrref{LLRQ_LIBM_FMODL_FMODL_04}
 *    1. If @p{ux.bits.exp} is less than @p{uy.bits.exp}, or @p{ux.bits.manh} is
 *       less than or equal to @p{uy.bits.manh} and either @p{ux.bits.manh} is
 *       less than @p{uy.bits.manh} or @p{ux.bits.manl} is less than
 *       @p{uy.bits.manl}: @llrref{LLRQ_LIBM_FMODL_FMODL_03}
 *       1. Return @p x.
 *    2. If @p{ux.bits.manh} is equal to @p{uy.bits.manh} and @p{ux.bits.manl}
 *       is equal to @p{uy.bits.manl}: @llrref{LLRQ_LIBM_FMODL_FMODL_04}
 *       1. Return @p{Zero[sx]}.
 * 6. If @p{ux.bits.exp} is equal to @p 0: @llrref{LLRQ_LIBM_FMODL_FMODL_05}
 *    1. Multiply @p{ux.e} by @p{0x1.0p512}.
 *    2. Set @p ix to @p{ux.bits.exp - (LDBL_EXP_BIAS + 512)}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_FMODL_FMODL_06}
 *    1. Set @p ix to @p{ux.bits.exp - LDBL_EXP_BIAS}.
 * 8. If @p{uy.bits.exp} is equal to @p 0: @llrref{LLRQ_LIBM_FMODL_FMODL_07}
 *    1. Multiply @p{uy.e} by @p{0x1.0p512}.
 *    2. Set @p iy to @p{uy.bits.exp - (LDBL_EXP_BIAS + 512)}.
 * 9. Otherwise: @llrref{LLRQ_LIBM_FMODL_FMODL_08}
 *    1. Set @p iy to @p{uy.bits.exp - LDBL_EXP_BIAS}.
 * 10. Set @p hx to @p{LDBL_SET_NBIT(ux.bits.manh)}.
 *     @llrref{LLRQ_LIBM_FMODL_FMODL_09}
 * 11. Set @p hy to @p{LDBL_SET_NBIT(uy.bits.manh)}.
 *     @llrref{LLRQ_LIBM_FMODL_FMODL_09}
 * 12. Set @p lx to @p{ux.bits.manl}. @llrref{LLRQ_LIBM_FMODL_FMODL_09}
 * 13. Set @p ly to @p{uy.bits.manl}. @llrref{LLRQ_LIBM_FMODL_FMODL_09}
 * 14. Set @p n to @p{ix - iy}. @llrref{LLRQ_LIBM_FMODL_FMODL_09}
 * 15. While @p{n--} is true: @llrref{LLRQ_LIBM_FMODL_FMODL_09}
 *     1. Set @p hz to @p{hx - hy}.
 *     2. Set @p lz to @p{lx - ly}.
 *     3. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_FMODL_FMODL_10}
 *        1. Subtract @p 1 from @p hz.
 *     4. If @p hz is less than @p 0: @llrref{LLRQ_LIBM_FMODL_FMODL_11}
 *        1. Set @p hx to @p{hx + hx + (lx >> LDBL_MANL_SHIFT)}.
 *        2. Set @p lx to @p{lx + lx}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_FMODL_FMODL_12},
 *        @llrref{LLRQ_LIBM_FMODL_FMODL_13}
 *        1. If @p{(hz | lz)} is equal to @p 0:
 *           @llrref{LLRQ_LIBM_FMODL_FMODL_12}
 *           1. Return @p{Zero[sx]}.
 *        2. Set @p hx to @p{hz + hz + (lz >> LDBL_MANL_SHIFT)}.
 *           @llrref{LLRQ_LIBM_FMODL_FMODL_13}
 *        3. Set @p lx to @p{lz + lz}. @llrref{LLRQ_LIBM_FMODL_FMODL_13}
 * 16. Set @p hz to @p{hx - hy}. @llrref{LLRQ_LIBM_FMODL_FMODL_14}
 * 17. Set @p lz to @p{lx - ly}. @llrref{LLRQ_LIBM_FMODL_FMODL_14}
 * 18. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_FMODL_FMODL_15}
 *     1. Subtract @p 1 from @p hz.
 * 19. If @p hz is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_FMODL_FMODL_16}
 *     1. Set @p hx to @p hz.
 *     2. Set @p lx to @p lz.
 * 20. If @p{(hx | lx)} is equal to @p 0: @llrref{LLRQ_LIBM_FMODL_FMODL_17}
 *     1. Return @p{Zero[sx]}.
 * 21. While @p hx is less than @p{(int64_t)(1ULL << LDBL_HFRAC_BITS)}:
 *     @llrref{LLRQ_LIBM_FMODL_FMODL_18}
 *     1. Set @p hx to @p{hx + hx + (lx >> LDBL_MANL_SHIFT)}.
 *     2. Set @p lx to @p{lx + lx}.
 *     3. Subtract @p 1 from @p iy.
 * 22. Set @p{ux.bits.manh} to @p hx. @llrref{LLRQ_LIBM_FMODL_FMODL_18}
 * 23. Set @p{ux.bits.manl} to @p lx. @llrref{LLRQ_LIBM_FMODL_FMODL_18}
 * 24. If @p iy is less than @p{LDBL_MIN_EXP}: @llrref{LLRQ_LIBM_FMODL_FMODL_19}
 *     1. Set @p{ux.bits.exp} to @p{iy + (LDBL_EXP_BIAS + 512)}.
 *     2. Multiply @p{ux.e} by @p{0x1p-512}.
 * 25. Otherwise: @llrref{LLRQ_LIBM_FMODL_FMODL_20}
 *     1. Set @p{ux.bits.exp} to @p{iy + LDBL_EXP_BIAS}.
 * 26. Set @p x to @p{ux.e * one}. @llrref{LLRQ_LIBM_FMODL_FMODL_21}
 * 27. Return @p x. @llrref{LLRQ_LIBM_FMODL_FMODL_21}
 *
 * @calls
 * None.
 */
long double
fmodl(long double x, long double y)
{
	ieee_l2bits_t ux, uy;
	int64_t hx,hz;	/* We need a carry bit even if LDBL_MANH_SIZE is 32. */
	ldbl_manh_t hy;
	ldbl_manl_t lx,ly,lz;
	int ix,iy,n,sx;

	ux.e = x;
	uy.e = y;
	sx = ux.bits.sign;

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
		return x;		/* |x|<|y| return x or x-y */
	    }
	    if(ux.bits.manh == uy.bits.manh && ux.bits.manl == uy.bits.manl) {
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

	while(n--) {
	    hz = hx - hy;lz = lx - ly;
	    if(lx < ly) {
		hz -= 1;
	    }
	    if(hz < 0){hx = hx + hx + (lx >> LDBL_MANL_SHIFT); lx = lx + lx;}
	    else {
		if ((hz | lz) == 0) {		/* return sign(x)*0 */
		    return Zero[sx];
		}
		hx = hz + hz + (lz >> LDBL_MANL_SHIFT); lx = lz + lz;
	    }
	}
	hz = hx - hy;lz = lx - ly;
	if(lx < ly) {
	    hz -= 1;
	}
	if(hz >= 0) {hx = hz;lx = lz;}

    /* convert back to floating value and restore the sign */
	if((hx | lx) == 0) {			/* return sign(x)*0 */
	    return Zero[sx];
	}
	while(hx < (int64_t)(1ULL << LDBL_HFRAC_BITS)) { /* normalize x */
	    hx = hx + hx + (lx >> LDBL_MANL_SHIFT); lx = lx + lx;
	    iy -= 1;
	}
	ux.bits.manh = hx; /* The mantissa is truncated here if needed. */
	ux.bits.manl = lx;
	if (iy < LDBL_MIN_EXP) {
	    ux.bits.exp = iy + (LDBL_EXP_BIAS + 512);
	    ux.e *= 0x1p-512;
	} else {
	    ux.bits.exp = iy + LDBL_EXP_BIAS;
	}
	x = ux.e * one;		/* create necessary signal */
	return x;		/* exact output */
}
