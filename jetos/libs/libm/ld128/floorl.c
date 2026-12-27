/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_floorl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/floorl.c: the code for the long double of arm64 (binary128,
 * whose leading bit is implicit), built for that architecture only, the code
 * for the other format being in libpok/libm/ld80/floorl.c; the union is the
 * typedef ieee_l2bits_t of libpok/libm/fpmath.h, initialized by an assignment;
 * the macros MANH_SIZE and INC_MANH are LDBL_MANH_BITS and LDBL_INC_MANH() of
 * libpok/libm/arm64/_fpmath.h; an infinity or a NaN gives x + x (a quiet NaN
 * and the invalid exception for a signaling NaN), as ceil(), floor() and
 * trunc() give it, instead of x unchanged; the alias of the binary128 name
 * (__weak_reference), which libpok doesn't have, is left out; the file and the
 * function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces; if and else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * floorl(x)
 * Return x rounded toward -inf to integral value
 * Method:
 *	Bit twiddling.
 * Exception:
 *	Inexact flag raised if x not equal to floorl(x).
 */

/**
 * @file
 * floorl() of libm for the long double of arm64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"

static const long double huge = 1.0e300;

/**
 * @funcname floorl
 *
 * @description
 * Computes x rounded to an integral value downward (C standard), for the long
 * double of arm64 (binary128, whose leading bit is implicit): it clears the
 * fractional bits of the significand of x (bit twiddling), first adding the
 * unit of its last integral bit when x is negative and not an integral value,
 * and gives 0 or -1 when the magnitude of x is less than 1.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return x rounded downward.
 *
 * @globals
 * @table
 * @row{huge, const long double, A large number, 1.0e300: @p{huge + x} raises
 *   the inexact exception for a small x}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{e, int, The unbiased exponent of x}
 * @row{m, uint64_t, The fractional bits of a field of the significand (one in
 *   each of two blocks)}
 * @row{o, uint64_t, @p{u.bits.manl} before the addition, to detect a carry}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}: If @p x is finite and not an
 *   integral value, @p floorl() shall return the largest integral value that is
 *   not greater than @p x, with the sign of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_04, LLRQ_LIBM_FLOORL_ARM64_FLOORL_05,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_06, LLRQ_LIBM_FLOORL_ARM64_FLOORL_08,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_09, LLRQ_LIBM_FLOORL_ARM64_FLOORL_10,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_11, LLRQ_LIBM_FLOORL_ARM64_FLOORL_13,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 * - @hlrid{HLRQ_LIBM_FLOORL_ARM64_FLOORL_02}: If @p x is an integral value, +0,
 *   -0 or an infinity, @p floorl() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORL_ARM64_FLOORL_02,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_03, LLRQ_LIBM_FLOORL_ARM64_FLOORL_07,
 *     LLRQ_LIBM_FLOORL_ARM64_FLOORL_12, LLRQ_LIBM_FLOORL_ARM64_FLOORL_13}
 * - @hlrid{HLRQ_LIBM_FLOORL_ARM64_FLOORL_03}: If @p x is a quiet NaN,
 *   @p floorl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORL_ARM64_FLOORL_12}
 * - @hlrid{HLRQ_LIBM_FLOORL_ARM64_FLOORL_04}: If @p x is a signaling NaN,
 *   @p floorl() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORL_ARM64_FLOORL_12}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01}: If @p e, the unbiased exponent of
 *   @p x (@p{u.bits.exp - LDBL_MAX_EXP + 1}), is less than 0 and @p x is not +0
 *   or -0 (@p{u.bits.exp} is greater than 0 or @p{(u.bits.manh | u.bits.manl)}
 *   is not 0) (@p{huge + x} is then greater than 0), and the sign bit of @p x,
 *   @p{u.bits.sign}, is set, @p floorl() shall set @p{u.e} to -1.0.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_02}: If @p e is less than 0 and @p x
 *   is +0 or -0, @p floorl() shall leave @p{u.e} as it is.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_02}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_03}: If @p e is at least 0 and less
 *   than @p{LDBL_MANH_BITS - 1} and @p{((u.bits.manh & m) | u.bits.manl)}, with
 *   @p m @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)} (the fractional bits of
 *   @p{u.bits.manh}), is 0 (@p x is an integral value), @p floorl() shall
 *   return @p x.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_02}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04}: If @p e is 0, @p{((u.bits.manh &
 *   m) | u.bits.manl)}, with @p m @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)}
 *   (the fractional bits of @p{u.bits.manh}), is not 0 (@p x is not an integral
 *   value) and @p{u.bits.sign} is not 0 (@p x is negative), @p floorl() shall
 *   increment @p{u.bits.exp} (the implicit leading bit becomes 2).
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05}: If @p e is greater than 0 and
 *   less than @p{LDBL_MANH_BITS - 1}, @p{((u.bits.manh & m) | u.bits.manl)},
 *   with @p m @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)} (the fractional
 *   bits of @p{u.bits.manh}), is not 0 and @p{u.bits.sign} is not 0 (@p x is
 *   negative), @p floorl() shall add @p{1llu << (LDBL_MANH_BITS - e - 1)}, the
 *   unit of the last integral bit, to @p{u.bits.manh} with @p{LDBL_INC_MANH()}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_06}: If @p e is at least 0 and less
 *   than @p{LDBL_MANH_BITS - 1} and @p{((u.bits.manh & m) | u.bits.manl)}, with
 *   @p m @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)} (the fractional bits of
 *   @p{u.bits.manh}), is not 0 (@p{huge + x} is then greater than 0),
 *   @p floorl() shall clear the bits @p m of @p{u.bits.manh} and set
 *   @p{u.bits.manl} to 0.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_07}: If @p e is at least
 *   @p{LDBL_MANH_BITS - 1} and less than @p{LDBL_MANT_DIG - 1} and
 *   @p{(u.bits.manl & m)}, with @p m @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG +
 *   e + 1)} (the fractional bits of @p{u.bits.manl}), is 0 (@p x is an integral
 *   value), @p floorl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_02}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_08}: If @p e is at least
 *   @p{LDBL_MANH_BITS - 1} and less than @p{LDBL_MANT_DIG - 1}, @p{(u.bits.manl
 *   & m)}, with @p m @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1)} (the
 *   fractional bits of @p{u.bits.manl}), is not 0, @p{u.bits.sign} is not 0
 *   (@p x is negative) and @p e is equal to @p{LDBL_MANH_BITS - 1}, @p floorl()
 *   shall add 1 to @p{u.bits.manh} with @p{LDBL_INC_MANH()}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09}: If @p e is greater than
 *   @p{LDBL_MANH_BITS - 1} and less than @p{LDBL_MANT_DIG - 1}, @p{(u.bits.manl
 *   & m)}, with @p m @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1)} (the
 *   fractional bits of @p{u.bits.manl}), is not 0 and @p{u.bits.sign} is not 0
 *   (@p x is negative), @p floorl() shall add @p{1llu << (LDBL_MANT_DIG - e -
 *   1)}, the unit of the last integral bit, to @p{u.bits.manl}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10}: If and only if @p e is greater
 *   than @p{LDBL_MANH_BITS - 1} and less than @p{LDBL_MANT_DIG - 1},
 *   @p{(u.bits.manl & m)}, with @p m @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG +
 *   e + 1)} (the fractional bits of @p{u.bits.manl}), is not 0, @p{u.bits.sign}
 *   is not 0 (@p x is negative) and @p{u.bits.manl} is then less than its value
 *   before, @p o (a carry), @p floorl() shall add 1 to @p{u.bits.manh} with
 *   @p{LDBL_INC_MANH()}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_11}: If @p e is at least
 *   @p{LDBL_MANH_BITS - 1} and less than @p{LDBL_MANT_DIG - 1} and
 *   @p{(u.bits.manl & m)}, with @p m @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG +
 *   e + 1)} (the fractional bits of @p{u.bits.manl}), is not 0 (@p{huge + x} is
 *   then greater than 0), @p floorl() shall clear the bits @p m of
 *   @p{u.bits.manl}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_12}: If @p e, the unbiased exponent of
 *   @p x (@p{u.bits.exp - LDBL_MAX_EXP + 1}), is equal to @p{LDBL_MAX_EXP}
 *   (@p x is an infinity or a NaN), @p floorl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_02,
 *     HLRQ_LIBM_FLOORL_ARM64_FLOORL_03, HLRQ_LIBM_FLOORL_ARM64_FLOORL_04}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_13}: If @p e is less than 0, or @p e
 *   is less than @p{LDBL_MANT_DIG - 1} and @p x is not an integral value, or
 *   @p e is at least @p{LDBL_MANT_DIG - 1} and not @p{LDBL_MAX_EXP},
 *   @p floorl() shall return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01,
 *     HLRQ_LIBM_FLOORL_ARM64_FLOORL_02}
 * - @llrid{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}: If @p e, the unbiased exponent of
 *   @p x (@p{u.bits.exp - LDBL_MAX_EXP + 1}), is less than 0 and @p x is not +0
 *   or -0 (@p{u.bits.exp} is greater than 0 or @p{(u.bits.manh | u.bits.manl)}
 *   is not 0) (@p{huge + x} is then greater than 0), and the sign bit of @p x,
 *   @p{u.bits.sign}, is not set, @p floorl() shall set @p{u.e} to 0.0.
 *   @traced_from{HLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_02},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_03},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_06},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_07},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_08},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_11},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_12},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_13},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 * 2. Set @p e to @p{u.bits.exp - LDBL_MAX_EXP + 1}.
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_02},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_03},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_06},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_07},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_08},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_11},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_12},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_13},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 * 3. If @p e is less than @p{LDBL_MANH_BITS - 1}:
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_02},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_03},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_06},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 *    1. If @p e is less than @p 0: @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_02},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 *       1. If @p{huge + x} is greater than @p{0.0}:
 *          1. If @p{u.bits.exp} is greater than @p 0 or @p{(u.bits.manh |
 *             u.bits.manl)} is not equal to @p 0:
 *             @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01},
 *             @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 *             1. If @p{u.bits.sign} is not equal to @p 0:
 *                @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_01}
 *                1. Set @p{u.e} to @p{-1.0}.
 *             2. Otherwise: @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_14}
 *                1. Set @p{u.e} to @p{0.0}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_03},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_06}
 *       1. Set @p m to @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)}.
 *       2. If @p{((u.bits.manh & m) | u.bits.manl)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_03}
 *          1. Return @p x.
 *       3. If @p{u.bits.sign} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04},
 *          @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05}
 *          1. If @p e is equal to @p 0:
 *             @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_04}
 *             1. Increment @p{u.bits.exp}.
 *          2. Otherwise: @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_05}
 *             1. Use the macro @p{LDBL_INC_MANH()} with the arguments @p u and
 *                @p{1llu << (LDBL_MANH_BITS - e - 1)}.
 *       4. If @p{huge + x} is greater than @p{0.0}:
 *          @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_06}
 *          1. Keep only the bits @p{~m} of @p{u.bits.manh}.
 *          2. Set @p{u.bits.manl} to @p 0.
 * 4. Otherwise, if @p e is less than @p{LDBL_MANT_DIG - 1}:
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_07},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_08},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10},
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_11}
 *    1. Set @p m to @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1)}.
 *    2. If @p{(u.bits.manl & m)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_07}
 *       1. Return @p x.
 *    3. If @p{u.bits.sign} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_08},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09},
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10}
 *       1. If @p e is equal to @p{LDBL_MANH_BITS - 1}:
 *          @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_08}
 *          1. Use the macro @p{LDBL_INC_MANH()} with the arguments @p u and
 *             @p 1.
 *       2. Otherwise: @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09},
 *          @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10}
 *          1. Set @p o to @p{u.bits.manl}.
 *             @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10}
 *          2. Add @p{1llu << (LDBL_MANT_DIG - e - 1)} to @p{u.bits.manl}.
 *             @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_09}
 *          3. If @p{u.bits.manl} is less than @p o:
 *             @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_10}
 *             1. Use the macro @p{LDBL_INC_MANH()} with the arguments @p u and
 *                @p 1.
 *    4. If @p{huge + x} is greater than @p{0.0}:
 *       @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_11}
 *       1. Keep only the bits @p{~m} of @p{u.bits.manl}.
 * 5. Otherwise, if @p e is equal to @p{LDBL_MAX_EXP}:
 *    @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_12}
 *    1. Return @p{x + x}.
 * 6. Return @p{u.e}. @llrref{LLRQ_LIBM_FLOORL_ARM64_FLOORL_13}
 *
 * @calls
 * None.
 */
long double
floorl(long double x)
{
	ieee_l2bits_t u;
	int e;

	u.e = x;
	e = u.bits.exp - LDBL_MAX_EXP + 1;
	if (e < LDBL_MANH_BITS - 1) {
		if (e < 0) {			/* raise inexact if x != 0 */
			if (huge + x > 0.0) {
				if (u.bits.exp > 0 ||
				    (u.bits.manh | u.bits.manl) != 0) {
					if (u.bits.sign != 0) {
						u.e = -1.0;
					} else {
						u.e = 0.0;
					}
				}
			}
		} else {
			uint64_t m = ((1llu << LDBL_MANH_BITS) - 1) >> (e + 1);
			if (((u.bits.manh & m) | u.bits.manl) == 0) {
				return (x);	/* x is integral */
			}
			if (u.bits.sign) {
				if (e == 0) {
					u.bits.exp++;
				} else {
					LDBL_INC_MANH(u,
					    1llu << (LDBL_MANH_BITS - e - 1));
				}
			}
			if (huge + x > 0.0) {	/* raise inexact flag */
				u.bits.manh &= ~m;
				u.bits.manl = 0;
			}
		}
	} else if (e < LDBL_MANT_DIG - 1) {
		uint64_t m = (uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1);
		if ((u.bits.manl & m) == 0) {
			return (x);	/* x is integral */
		}
		if (u.bits.sign) {
			if (e == LDBL_MANH_BITS - 1) {
				LDBL_INC_MANH(u, 1);
			} else {
				uint64_t o = u.bits.manl;
				u.bits.manl += 1llu << (LDBL_MANT_DIG - e - 1);
				if (u.bits.manl < o) {	/* got a carry */
					LDBL_INC_MANH(u, 1);
				}
			}
		}
		if (huge + x > 0.0) {		/* raise inexact flag */
			u.bits.manl &= ~m;
		}
	} else if (e == LDBL_MAX_EXP) {
		return (x + x);		/* inf or NaN */
	}
	return (u.e);
}
