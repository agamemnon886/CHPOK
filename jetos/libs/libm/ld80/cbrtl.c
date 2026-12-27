/*-
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (c) 2009-2011, Bruce D. Evans, Steven G. Kargl, David Schultz.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * The argument reduction and testing for exceptional cases was
 * written by Steven G. Kargl with input from Bruce D. Evans
 * and David A. Schultz.
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_cbrtl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld80/cbrtl.c: the code for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit), built for that architecture only, the
 * code for the other format being in libpok/libm/ld128/cbrtl.c; the unions are
 * the typedef ieee_l2bits_t of libpok/libm/fpmath.h; the format switch
 * LDBL_MANT_DIG == 64 / 113 is resolved: the rounding of the estimate for the
 * 80-bit format is kept, with the macro vd, which it defined in the function,
 * written out; BIAS is LDBL_EXP_BIAS of math_private.h; ENTERI() and RETURNI(),
 * which do nothing on x86_64 and arm64, are left out (a plain return) and so is
 * <ieeefp.h>, for i386; the alias of the binary128 name (__weak_reference),
 * which libpok doesn't have, is left out; the file and the function have
 * Doxygen headers, with their requirements.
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
 * cbrtl() of libm for the long double of x86_64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const unsigned
    B1 = 709958130;	/* B1 = (127-127.0/3-0.03306235651)*2**23 */

/**
 * @funcname cbrtl
 *
 * @description
 * Computes the real cube root of x (C standard), for the long double of x86_64
 * (the 80-bit extended format, whose significand holds its leading bit): x is
 * reduced to [1, 8) with an exponent that is a multiple of 3, an estimate of
 * about 5 bits taken from the bits of a float is refined twice by Newton's
 * iteration in double to about 47 bits, rounded away from zero to 32 bits,
 * refined once more by Halley's iteration in long double (an error below 0.667
 * ulp, FreeBSD notes, when the rounding direction is to nearest) and scaled
 * back with the sign of x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The cube root of x, x for zeros and infinities, or a NaN.
 *
 * @globals
 * @table
 * @row{B1, const unsigned, The bias of the first estimate: 709958130,
 *   (127-127.0/3-0.03306235651) times 2 raised to the power 23}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then @p x reduced to [1, 2)}
 * @row{v, ieee_l2bits_t, The scale of the result: 2 raised to the power of a
 *   third of the exponent, with the sign of @p x}
 * @row{r, long double, The quotient of the Halley iteration}
 * @row{s, long double, The square of the estimate}
 * @row{t, long double, The estimate, then the result}
 * @row{w, long double, Twice the estimate}
 * @row{dr, double, The cube of the double estimate}
 * @row{dt, double, The double estimate}
 * @row{dx, double, The reduced @p x as a double}
 * @row{ft, float, The first estimate, of about 5 bits}
 * @row{fx, float, The reduced @p x as a float}
 * @row{hx, uint32_t, The bits of @p fx}
 * @row{expsign, uint16_t, The bits of the sign and the exponent of @p x}
 * @row{k, int, The exponent of @p x, then reduced to a multiple of 3}
 * @row{vd2, volatile double, 2 raised to the power 32}
 * @row{vd1, volatile double, 2 raised to the power -31}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}: If @p x is finite, @p cbrtl()
 *   shall return the real cube root of @p x within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_04, LLRQ_LIBM_CBRTL_X86_64_CBRTL_05,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_06, LLRQ_LIBM_CBRTL_X86_64_CBRTL_07,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_08, LLRQ_LIBM_CBRTL_X86_64_CBRTL_09,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * - @hlrid{HLRQ_LIBM_CBRTL_X86_64_CBRTL_02}: If @p x is +0 or -0, @p cbrtl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_001}
 *   @traces_to{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_03}
 * - @hlrid{HLRQ_LIBM_CBRTL_X86_64_CBRTL_03}: If @p x is an infinity, @p cbrtl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_001}
 *   @traces_to{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_02}
 * - @hlrid{HLRQ_LIBM_CBRTL_X86_64_CBRTL_04}: If @p x is a NaN, @p cbrtl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_POW_001}
 *   @traces_to{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01,
 *     LLRQ_LIBM_CBRTL_X86_64_CBRTL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01}: @p cbrtl() shall set @p{u.e} to
 *   @p x, @p expsign to @p{u.xbits.expsign} and @p k to @p{expsign & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01,
 *     HLRQ_LIBM_CBRTL_X86_64_CBRTL_02, HLRQ_LIBM_CBRTL_X86_64_CBRTL_03,
 *     HLRQ_LIBM_CBRTL_X86_64_CBRTL_04}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_02}: If @p k is @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} (@p x is an infinity or a NaN), @p cbrtl() shall return
 *   @p{x + x}.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_03,
 *     HLRQ_LIBM_CBRTL_X86_64_CBRTL_04}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_03}: If @p k is 0 and @p{(u.bits.manh |
 *   u.bits.manl)} is 0 (@p x is +0 or -0), @p cbrtl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_02}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04}: If @p k is 0 and @p{(u.bits.manh |
 *   u.bits.manl)} is not 0 (@p x is subnormal), @p cbrtl() shall multiply
 *   @p{u.e} by @p{0x1.0p514}, set @p k to @p{u.bits.exp} and subtract
 *   @p{LDBL_EXP_BIAS + 514} from @p k.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_05}: If @p k is neither 0 nor
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}, @p cbrtl() shall subtract
 *   @p{LDBL_EXP_BIAS} from @p k.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06}: If @p x is finite and not zero,
 *   @p cbrtl() shall set @p{u.xbits.expsign} to @p{LDBL_EXP_BIAS}, @p{v.e} to 1
 *   and @p x to @p{u.e}.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_07}: If @p x is finite and not zero and
 *   @p{k % 3} is 1 or -2, @p cbrtl() shall set @p x to @p{2 * x} and decrement
 *   @p k.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_08}: If @p x is finite and not zero and
 *   @p{k % 3} is 2 or -1, @p cbrtl() shall set @p x to @p{4 * x} and subtract 2
 *   from @p k.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_09}: If @p x is finite and not zero and
 *   @p{k % 3} is 0, @p cbrtl() shall leave @p x and @p k as they are.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 * - @llrid{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}: If @p x is finite and not zero,
 *   @p cbrtl() shall set @p{v.xbits.expsign} to @p{(expsign & 0x8000) |
 *   (LDBL_EXP_BIAS + k / 3)}, @p fx to @p x, @p ft to the float whose bits are
 *   @p{(hx & 0x7fffffff) / 3 + B1}, with @p hx the bits of @p fx, @p dx to @p x
 *   and @p dt to @p ft, then twice @p dr to @p{dt * dt * dt} and @p dt to
 *   @p{dt * (dx + dx + dr) / (dx + dr + dr)}, set @p vd2 to @p{0x1.0p32},
 *   @p vd1 to @p{0x1.0p-31} and @p t to @p{dt + ((long double)vd2 + vd1) -
 *   0x1.0p32}, @p s to @p{t * t}, @p r to @p{x / s}, @p w to @p{t + t}, @p r to
 *   @p{(r - t) / (w + r)} and @p t to @p{t + t * r}, multiply @p t by @p{v.e}
 *   and return @p t.
 *   @traced_from{HLRQ_LIBM_CBRTL_X86_64_CBRTL_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_02},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_03},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_05},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_07},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_08},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_09},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 2. Set @p expsign to @p{u.xbits.expsign}.
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_02},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_03},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_05},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_07},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_08},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_09},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 3. Set @p k to @p{expsign & 0x7fff}.
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_01},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_02},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_03},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_05},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_07},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_08},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_09},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 4. If @p k is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_02}
 *    1. Return @p{(x + x)}.
 * 5. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_03},
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04}
 *    1. If @p{(u.bits.manh | u.bits.manl)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_03}
 *       1. Return @p{(x)}.
 *    2. Multiply @p{u.e} by @p{0x1.0p514}.
 *       @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04}
 *    3. Set @p k to @p{u.bits.exp}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04}
 *    4. Subtract @p{LDBL_EXP_BIAS + 514} from @p k.
 *       @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_04}
 * 6. Otherwise: @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_05}
 *    1. Subtract @p{LDBL_EXP_BIAS} from @p k.
 * 7. Set @p{u.xbits.expsign} to @p{LDBL_EXP_BIAS}.
 *    @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06}
 * 8. Set @p{v.e} to @p 1. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06}
 * 9. Set @p x to @p{u.e}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_06}
 * 10. Depending on @p{k % 3}: @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_07},
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_08},
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_09}
 *     1. Case @p 1 and case @p -2: @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_07}
 *        1. Set @p x to @p{2 * x}.
 *        2. Decrement @p k.
 *        3. Leave the switch.
 *     2. Case @p 2 and case @p -1: @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_08}
 *        1. Set @p x to @p{4 * x}.
 *        2. Subtract @p 2 from @p k.
 *        3. Leave the switch.
 * 11. Set @p{v.xbits.expsign} to @p{(expsign & 0x8000) | (LDBL_EXP_BIAS + k /
 *     3)}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 12. Set @p fx to @p x. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 13. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p fx.
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 14. Use the macro @p SET_FLOAT_WORD() with the arguments @p ft and @p{((hx &
 *     0x7fffffff) / 3 + B1)}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 15. Set @p dx to @p x. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 16. Set @p dt to @p ft. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 17. Set @p dr to @p{dt * dt * dt}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 18. Set @p dt to @p{dt * (dx + dx + dr) / (dx + dr + dr)}.
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 19. Set @p dr to @p{dt * dt * dt}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 20. Set @p dt to @p{dt * (dx + dx + dr) / (dx + dr + dr)}.
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 21. Set @p vd2 to @p{0x1.0p32}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 22. Set @p vd1 to @p{0x1.0p-31}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 23. Set @p t to @p{dt + ((long double)vd2 + vd1) - 0x1.0p32}.
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 24. Set @p s to @p{t * t}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 25. Set @p r to @p{x / s}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 26. Set @p w to @p{t + t}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 27. Set @p r to @p{(r - t) / (w + r)}.
 *     @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 28. Set @p t to @p{t + t * r}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 29. Multiply @p t by @p{v.e}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 * 30. Return @p{(t)}. @llrref{LLRQ_LIBM_CBRTL_X86_64_CBRTL_10}
 *
 * @calls
 * None.
 */
long double
cbrtl(long double x)
{
	ieee_l2bits_t u, v;
	long double r, s, t, w;
	double dr, dt, dx;
	float ft, fx;
	uint32_t hx;
	uint16_t expsign;
	int k;

	u.e = x;
	expsign = u.xbits.expsign;
	k = expsign & 0x7fff;

	/*
	 * If x = +-Inf, then cbrt(x) = +-Inf.
	 * If x = NaN, then cbrt(x) = NaN.
	 */
	if (k == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
		return (x + x);
	}

	if (k == 0) {
		/* If x = +-0, then cbrt(x) = +-0. */
		if ((u.bits.manh | u.bits.manl) == 0) {
			return (x);
		}
		/* Adjust subnormal numbers. */
		u.e *= 0x1.0p514;
		k = u.bits.exp;
		k -= LDBL_EXP_BIAS + 514;
	} else {
		k -= LDBL_EXP_BIAS;
	}
	u.xbits.expsign = LDBL_EXP_BIAS;
	v.e = 1;

	x = u.e;
	switch (k % 3) {
	case 1:
	case -2:
		x = 2 * x;
		k--;
		break;
	case 2:
	case -1:
		x = 4 * x;
		k -= 2;
		break;
	}
	v.xbits.expsign = (expsign & 0x8000) | (LDBL_EXP_BIAS + k / 3);

	/*
	 * The following is the guts of s_cbrtf, with the handling of
	 * special values removed and extra care for accuracy not taken,
	 * but with most of the extra accuracy not discarded.
	 */

	/* ~5-bit estimate: */
	fx = x;
	GET_FLOAT_WORD(hx, fx);
	SET_FLOAT_WORD(ft, ((hx & 0x7fffffff) / 3 + B1));

	/* ~16-bit estimate: */
	dx = x;
	dt = ft;
	dr = dt * dt * dt;
	dt = dt * (dx + dx + dr) / (dx + dr + dr);

	/* ~47-bit estimate: */
	dr = dt * dt * dt;
	dt = dt * (dx + dx + dr) / (dx + dr + dr);

	/*
	 * dt is cbrtl(x) to ~47 bits (after x has been reduced to 1 <= x < 8).
	 * Round it away from zero to 32 bits (32 so that t*t is exact, and
	 * away from zero for technical reasons).
	 */
	volatile double vd2 = 0x1.0p32;
	volatile double vd1 = 0x1.0p-31;

	t = dt + ((long double)vd2 + vd1) - 0x1.0p32;

	/*
	 * Final step Halley iteration to 64 or 113 bits with
	 * error < 0.667 ulps
	 */
	s = t * t;				/* t*t is exact */
	r = x / s; /* error <= 0.5 ulps; |r| < |t| */
	w = t + t;				/* t+t is exact */
	r = (r - t) / (w + r);			/* r-t is exact; w+r ~= 3*t */
	t = t + t * r;			/* error <= (0.5 + 0.5/3) * ulp */

	t *= v.e;
	return (t);
}
