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
 * lib/msun/src/s_nextafterl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as nextafterl.c: the unions are the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; the check of the format (#error) is left out;
 * nexttowardl() is a function of its own (nexttowardl.c) instead of an alias
 * (__strong_reference); the alias of the binary128 name (__weak_reference),
 * which libpok doesn't have, is left out; the underflow exception is raised by
 * squaring x, as nextafter() raises it, instead of the result, whose square
 * raised nothing when it was 0; the comparisons that ^ combines are in
 * parentheses (-Wparentheses); the file and the function have Doxygen headers,
 * with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/* IEEE functions
 *	nextafter(x,y)
 *	return the next machine floating-point number of x in the
 *	direction toward y.
 *   Special cases:
 */

/**
 * @file
 * nextafterl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>

#include "fpmath.h"
#include "math.h"
#include "math_private.h"

/**
 * @funcname nextafterl
 *
 * @description
 * Computes the next long double after x in the direction of y (C standard): it
 * adds 1 to the significand of x, or subtracts 1, carrying into the exponent,
 * gives the smallest subnormal with the sign of y for a zero x, and raises the
 * overflow exception for an infinite result and the underflow exception for a
 * subnormal or zero one.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{y, long double, [in] The direction.}
 * @endtable
 *
 * @return The next long double after x in the direction of y, y if x is equal
 * to it, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, volatile long double, The value whose computation raises the overflow
 *   or the underflow exception}
 * @row{ux, ieee_l2bits_t, @p x and its fields, then the result}
 * @row{uy, ieee_l2bits_t, @p y and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01}: If @p x and @p y are not NaNs
 *   and not equal, and the next long double after @p x in the direction of @p y
 *   is finite and normal, @p nextafterl() shall return that long double.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_08, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_09,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_02}: If @p x is equal to @p y,
 *   @p nextafterl() shall return @p y.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_02}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}: If @p x or @p y is a NaN,
 *   @p nextafterl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}: If @p x is finite and the next
 *   long double after @p x in the direction of @p y is an infinity,
 *   @p nextafterl() shall return @p{HUGE_VALL} with the sign of @p x and raise
 *   @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_09,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_12, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}: If @p x and @p y are not equal
 *   and the next long double after @p x in the direction of @p y is subnormal
 *   or zero, @p nextafterl() shall return that long double and raise
 *   @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_08, LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_13,
 *     LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01}: If @p x or @p y is a NaN
 *   (@p{__isnanl()} returns a value other than 0 for it), @p nextafterl() shall
 *   return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_02}: If @p x and @p y are not NaNs
 *   and @p x is equal to @p y, @p nextafterl() shall return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_02}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}: If @p x and @p y are not NaNs
 *   and not equal and @p x is 0, @p nextafterl() shall set @p{ux.e} to the
 *   smallest subnormal long double with the sign of @p y (@p{ux.bits.manh} 0,
 *   @p{ux.bits.manl} 1, @p{ux.bits.sign} that of @p y) and @p t to the square
 *   of @p{ux.e}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}: If @p x and @p y are not NaNs
 *   and not equal, @p x is 0 and @p t is equal to @p{ux.e}, @p nextafterl()
 *   shall return @p t.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}: If @p x and @p y are not NaNs
 *   and not equal, @p x is 0 and @p t is not equal to @p{ux.e}, @p nextafterl()
 *   shall return @p{ux.e}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06}: If @p x and @p y are not NaNs
 *   and not equal and @p x is not 0 and @p{(x > 0.0) ^ (x < y)} is true (the
 *   step goes toward zero), @p{ux.bits.manl} is 0 and @p{ux.bits.manh} without
 *   @p{LDBL_NBIT} is 0, @p nextafterl() shall decrement @p{ux.bits.exp}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07}: If @p x and @p y are not NaNs
 *   and not equal and @p x is not 0 and @p{(x > 0.0) ^ (x < y)} is true (the
 *   step goes toward zero) and @p{ux.bits.manl} is 0, @p nextafterl() shall set
 *   @p{ux.bits.manh} to @p{(ux.bits.manh - 1) | (ux.bits.manh & LDBL_NBIT)}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_08}: If @p x and @p y are not NaNs
 *   and not equal and @p x is not 0 and @p{(x > 0.0) ^ (x < y)} is true (the
 *   step goes toward zero), @p nextafterl() shall decrement @p{ux.bits.manl}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_09}: If @p x and @p y are not NaNs
 *   and not equal and @p x is not 0 and @p{(x > 0.0) ^ (x < y)} is false (the
 *   step goes away from zero), @p nextafterl() shall increment
 *   @p{ux.bits.manl}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10}: If and only if @p x and @p y
 *   are not NaNs and not equal and @p x is not 0 and @p{(x > 0.0) ^ (x < y)} is
 *   false (the step goes away from zero) and @p{ux.bits.manl} is 0 after the
 *   increment, @p nextafterl() shall set @p{ux.bits.manh} to @p{(ux.bits.manh +
 *   1) | (ux.bits.manh & LDBL_NBIT)}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11}: If and only if @p x and @p y
 *   are not NaNs and not equal and @p x is not 0 and @p{(x > 0.0) ^ (x < y)} is
 *   false (the step goes away from zero), @p{ux.bits.manl} is 0 after the
 *   increment and @p{ux.bits.manh} without @p{LDBL_NBIT} is then 0,
 *   @p nextafterl() shall increment @p{ux.bits.exp}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_12}: If and only if @p x is not 0
 *   and the new @p{ux.bits.exp} is @p{0x7fff} (the result is an infinity),
 *   @p nextafterl() shall set @p t, a volatile long double, to @p{x + x}, which
 *   raises the overflow and inexact exceptions.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_13}: If and only if @p x is not 0
 *   and the new @p{ux.bits.exp} is 0 (the result is subnormal or zero),
 *   @p nextafterl() shall clear the leading bit of @p ux with @p{mask_nbit_l()}
 *   and set @p t to @p{x * x}, which raises the underflow and inexact
 *   exceptions.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}: If @p x and @p y are not NaNs
 *   and not equal and @p x is not 0, @p nextafterl() shall return @p{ux.e}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01,
 *     HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04, HLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 *
 * @design
 * 1. If @p{isnan(x)} holds or @p{isnan(y)} holds:
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_01}
 *    1. Return @p{x + y}.
 * 2. If @p x is equal to @p y: @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_02}
 *    1. Return @p y.
 * 3. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_12},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_13},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 * 4. Set @p{uy.e} to @p y. @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}
 * 5. If @p x is equal to @p{0.0}: @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 *    1. Set @p{ux.bits.manh} to @p 0.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}
 *    2. Set @p{ux.bits.manl} to @p 1.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}
 *    3. Set @p{ux.bits.sign} to @p{uy.bits.sign}.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}
 *    4. Set @p t to @p{ux.e * ux.e}.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_03}
 *    5. If @p t is equal to @p{ux.e}:
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_04}
 *       1. Return @p t.
 *    6. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_05}
 *       1. Return @p{ux.e}.
 * 6. If @p{(x > 0.0) ^ (x < y)} is true:
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_08}
 *    1. If @p{ux.bits.manl} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06},
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07}
 *       1. If @p{(ux.bits.manh & ~LDBL_NBIT)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_06}
 *          1. Subtract @p 1 from @p{ux.bits.exp}.
 *       2. Set @p{ux.bits.manh} to @p{(ux.bits.manh - 1) | (ux.bits.manh &
 *          LDBL_NBIT)}. @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_07}
 *    2. Subtract @p 1 from @p{ux.bits.manl}.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_08}
 * 7. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11}
 *    1. Add @p 1 to @p{ux.bits.manl}.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_09}
 *    2. If @p{ux.bits.manl} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10},
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11}
 *       1. Set @p{ux.bits.manh} to @p{(ux.bits.manh + 1) | (ux.bits.manh &
 *          LDBL_NBIT)}. @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_10}
 *       2. If @p{(ux.bits.manh & ~LDBL_NBIT)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_11}
 *          1. Add @p 1 to @p{ux.bits.exp}.
 * 8. If @p{ux.bits.exp} is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_12}
 *    1. Set @p t to @p{x + x}.
 * 9. If @p{ux.bits.exp} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_13},
 *    @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 *    1. Use the macro @p{mask_nbit_l()} with the argument @p ux.
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_13}
 *    2. Set @p t to @p{x * x}. @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_13}
 *    3. If @p t is not equal to @p{ux.e}:
 *       @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 *       1. Return @p{ux.e}.
 * 10. Return @p{ux.e}. @llrref{LLRQ_LIBM_NEXTAFTERL_NEXTAFTERL_14}
 *
 * @calls
 * - `__isnanl()`
 */
long double
nextafterl(long double x, long double y)
{
	volatile long double t;
	ieee_l2bits_t ux, uy;

	if (isnan(x) || isnan(y)) {
	   return x + y;	/* x or y is nan */
	}
	if(x == y) {
	    return y;		/* x=y, return y */
	}

	ux.e = x;
	uy.e = y;

	if(x == 0.0) {
	    ux.bits.manh = 0;			/* return +-minsubnormal */
	    ux.bits.manl = 1;
	    ux.bits.sign = uy.bits.sign;
	    t = ux.e * ux.e;
	    if(t == ux.e) {
		return t;
	    } else {
		return ux.e; /* raise underflow flag */
	    }
	}
	if((x > 0.0) ^ (x < y)) {		/* x -= ulp */
	    if(ux.bits.manl == 0) {
		if ((ux.bits.manh & ~LDBL_NBIT) == 0) {
		    ux.bits.exp -= 1;
		}
		ux.bits.manh = (ux.bits.manh - 1) | (ux.bits.manh & LDBL_NBIT);
	    }
	    ux.bits.manl -= 1;
	} else {				/* x += ulp */
	    ux.bits.manl += 1;
	    if(ux.bits.manl == 0) {
		ux.bits.manh = (ux.bits.manh + 1) | (ux.bits.manh & LDBL_NBIT);
		if ((ux.bits.manh & ~LDBL_NBIT) == 0) {
		    ux.bits.exp += 1;
		}
	    }
	}
	if(ux.bits.exp == 0x7fff) {
	    t = x + x;	/* overflow  */
	}
	if(ux.bits.exp == 0) {			/* underflow */
	    mask_nbit_l(ux);
	    t = x * x;
	    if(t != ux.e) {			/* raise underflow flag */
		return ux.e;
	    }
	}
	return ux.e;
}
