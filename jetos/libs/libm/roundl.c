/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2003, Steven G. Kargl
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_roundl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as roundl.c: the code for i386 (<ieeefp.h>, ENTERI() and RETURNI(),
 * which set and restore the precision of the x87 unit there) is left out,
 * RETURNI(t) being return (t) on the other architectures; the alias of the
 * binary128 name (__weak_reference), which libpok doesn't have, is left out;
 * the file and the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * roundl() of libm (FreeBSD msun).
 */

#include <float.h>

#include "fpmath.h"
#include "math.h"
#include "math_private.h"

/**
 * @funcname roundl
 *
 * @description
 * Computes x rounded to the nearest integral value, a value halfway between two
 * integral values rounded away from zero (C standard): it rounds the magnitude
 * of x downward with floorl() and adds 1 when the fraction removed is at least
 * one half.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return x rounded to the nearest integral value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, long double, The magnitude of x rounded downward, then to the
 *   nearest}
 * @row{hx, uint16_t, The sign and exponent bits of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ROUNDL_ROUNDL_01}: If @p x is finite and not an integral
 *   value, @p roundl() shall return the integral value nearest to @p x, a value
 *   halfway between two integral values rounded away from zero, with the sign
 *   of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDL_ROUNDL_02, LLRQ_LIBM_ROUNDL_ROUNDL_03,
 *     LLRQ_LIBM_ROUNDL_ROUNDL_04, LLRQ_LIBM_ROUNDL_ROUNDL_05,
 *     LLRQ_LIBM_ROUNDL_ROUNDL_06, LLRQ_LIBM_ROUNDL_ROUNDL_07}
 * - @hlrid{HLRQ_LIBM_ROUNDL_ROUNDL_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p roundl() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDL_ROUNDL_01, LLRQ_LIBM_ROUNDL_ROUNDL_02,
 *     LLRQ_LIBM_ROUNDL_ROUNDL_04, LLRQ_LIBM_ROUNDL_ROUNDL_05,
 *     LLRQ_LIBM_ROUNDL_ROUNDL_07}
 * - @hlrid{HLRQ_LIBM_ROUNDL_ROUNDL_03}: If @p x is a quiet NaN, @p roundl()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDL_ROUNDL_01}
 * - @hlrid{HLRQ_LIBM_ROUNDL_ROUNDL_04}: If @p x is a signaling NaN, @p roundl()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_007}
 *   @traces_to{LLRQ_LIBM_ROUNDL_ROUNDL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_01}: If the exponent bits of @p x, @p{hx &
 *   0x7fff} (@p hx being the sign and exponent bits that @p{GET_LDBL_EXPSIGN()}
 *   gets), are @p{0x7fff} (@p x is an infinity or a NaN), @p roundl() shall
 *   return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_02, HLRQ_LIBM_ROUNDL_ROUNDL_03,
 *     HLRQ_LIBM_ROUNDL_ROUNDL_04}
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_02}: If @p x is finite (@p{hx & 0x7fff} is
 *   not @p{0x7fff}) and its sign bit, @p{hx & 0x8000}, is 0, @p roundl() shall
 *   call @p floorl() once with @p x and set @p t to its result.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_01, HLRQ_LIBM_ROUNDL_ROUNDL_02}
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_03}: If and only if @p x is finite, its sign
 *   bit is 0 and @p{t - x} is less than or equal to -0.5, @p roundl() shall add
 *   1 to @p t.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_01}
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_04}: If @p x is finite (@p{hx & 0x7fff} is
 *   not @p{0x7fff}) and its sign bit, @p{hx & 0x8000}, is 0, @p roundl() shall
 *   return @p t.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_01, HLRQ_LIBM_ROUNDL_ROUNDL_02}
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_05}: If @p x is finite (@p{hx & 0x7fff} is
 *   not @p{0x7fff}) and its sign bit, @p{hx & 0x8000}, is not 0, @p roundl()
 *   shall call @p floorl() once with @p{-x} and set @p t to its result.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_01, HLRQ_LIBM_ROUNDL_ROUNDL_02}
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_06}: If and only if @p x is finite, its sign
 *   bit is not 0 and @p{t + x} is less than or equal to -0.5, @p roundl() shall
 *   add 1 to @p t.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_01}
 * - @llrid{LLRQ_LIBM_ROUNDL_ROUNDL_07}: If @p x is finite (@p{hx & 0x7fff} is
 *   not @p{0x7fff}) and its sign bit, @p{hx & 0x8000}, is not 0, @p roundl()
 *   shall return @p{-t}.
 *   @traced_from{HLRQ_LIBM_ROUNDL_ROUNDL_01, HLRQ_LIBM_ROUNDL_ROUNDL_02}
 *
 * @design
 * 1. Use the macro @p{GET_LDBL_EXPSIGN()} with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_01}, @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_02},
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_03}, @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_04},
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_05}, @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_06},
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_07}
 * 2. If @p{(hx & 0x7fff)} is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_01}
 *    1. Return @p{x + x}.
 * 3. If @p{(hx & 0x8000)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_02}, @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_03},
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_04}
 *    1. Call @p floorl() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_02}
 *    2. If @p{t - x} is less than or equal to @p{-0.5L}:
 *       @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_03}
 *       1. Add @p 1 to @p t.
 *    3. Return @p t. @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_04}
 * 4. Otherwise: @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_05},
 *    @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_06}, @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_07}
 *    1. Call @p floorl() with the argument @p{-x}, and store the result in
 *       @p t. @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_05}
 *    2. If @p{t + x} is less than or equal to @p{-0.5L}:
 *       @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_06}
 *       1. Add @p 1 to @p t.
 *    3. Return @p{-t}. @llrref{LLRQ_LIBM_ROUNDL_ROUNDL_07}
 *
 * @calls
 * - floorl()
 */
long double
roundl(long double x)
{
	long double t;
	uint16_t hx;

	GET_LDBL_EXPSIGN(hx, x);
	if ((hx & 0x7fff) == 0x7fff) {
		return (x + x);
	}

	if (!(hx & 0x8000)) {
		t = floorl(x);
		if (t - x <= -0.5L) {
			t += 1;
		}
		return (t);
	} else {
		t = floorl(-x);
		if (t + x <= -0.5L) {
			t += 1;
		}
		return (-t);
	}
}
