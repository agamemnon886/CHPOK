/*-
 * Copyright (c) 2017, 2023 Steven G. Kargl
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
 * Modified by Kirill Brazhnikov, 2026-12-19: from FreeBSD
 * lib/msun/src/s_cospi.c and k_cospi.h (main, 2813ca7d2514): __kernel_cospi()
 * is the part of cospi() for a magnitude less than 1/4, with the kernel of
 * k_cospi.h written in it (its _2sumF() written out, double_t as double), for
 * neg_gam() of tgamma.c; the file and the function have Doxygen headers, with
 * their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__kernel_cospi()} of libm (FreeBSD msun): the cosine of
 * pi times x for a magnitude of x less than 1/4.
 */

#include "math_private.h"

static const double
pi_hi = 3.1415926814079285e+00,	/* 0x400921fb 0x58000000 */
pi_lo = -2.7818135228334233e-08;	/* 0xbe5dde97 0x3dcb3b3a */

/**
 * @funcname __kernel_cospi
 *
 * @description
 * Computes the cosine of pi times x for a magnitude of x less than 1/4, as
 * FreeBSD's cospi() does there: pi times the magnitude of x is computed in two
 * parts (pi as pi_hi + pi_lo, x split into 24 high bits and the rest) and
 * passed to @p{__kernel_cos()}; a magnitude less than 2 raised to the power -29
 * gives 1. neg_gam() of tgamma.c calls it for the reflection formula.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument, of magnitude less than 1/4.}
 * @endtable
 *
 * @return The cosine of pi times x.
 *
 * @globals
 * @table
 * @row{pi_hi, const double, pi rounded to its 24 high bits}
 * @row{pi_lo, const double, pi minus pi_hi}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, double, The magnitude of x}
 * @row{hi, double, The high part of pi times the magnitude of x}
 * @row{lo, double, The low part of pi times the magnitude of x}
 * @row{w, double, The sum of hi and lo, rounded}
 * @row{hx, uint32_t, The high word of x}
 * @row{ix, uint32_t, The high word of x without its sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_COSPI___KERNEL_COSPI_01}: If the magnitude of @p x is
 *   less than 1/4, @p{__kernel_cospi()} shall return the cosine of pi times
 *   @p x within 1 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_01,
 *     LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_01}: If @p ix, the high word of
 *   @p x without its sign bit, is less than @p{0x3e200000} and @p ax, the
 *   magnitude of @p x, converted to an @p{int} is 0, @p{__kernel_cospi()} shall
 *   return 1.
 *   @traced_from{HLRQ_LIBM_K_COSPI___KERNEL_COSPI_01}
 * - @llrid{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}: If @p ix is at least
 *   @p{0x3e200000}, or @p ax converted to an @p{int} is not 0,
 *   @p{__kernel_cospi()} shall set @p hi to @p ax converted to a float, @p lo
 *   to @p{(ax - hi) * (pi_lo + pi_hi) + hi * pi_lo} and @p hi to @p{hi *
 *   pi_hi}, then @p hi and @p lo to their sum rounded and its error, and return
 *   the result of @p{__kernel_cos()} called once with @p hi and @p lo.
 *   @traced_from{HLRQ_LIBM_K_COSPI___KERNEL_COSPI_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_01},
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_01},
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 3. Use the macro @p INSERT_WORDS() with the arguments @p ax, @p ix and @p lx.
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_01},
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 4. If @p ix is less than @p{0x3e200000}:
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_01}
 *    1. If @p{(int)ax} is equal to @p 0:
 *       1. Return @p{(1)}.
 * 5. Set @p hi to @p{(float)ax}. @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 6. Set @p lo to @p{ax - hi}. @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 7. Set @p lo to @p{lo * (pi_lo + pi_hi) + hi * pi_lo}.
 *    @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 8. Multiply @p hi by @p{pi_hi}. @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 9. Set @p w to @p{hi + lo}. @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 10. Set @p lo to @p{(hi - w) + lo}.
 *     @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 11. Set @p hi to @p w. @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 * 12. Call @p{__kernel_cos()} with the arguments @p hi and @p lo, and return
 *     its result. @llrref{LLRQ_LIBM_K_COSPI___KERNEL_COSPI_02}
 *
 * @calls
 * - `__kernel_cos()`
 */
double
__kernel_cospi(double x)
{
	double ax, hi, lo, w;
	uint32_t hx, ix, lx;

	EXTRACT_WORDS(hx, lx, x);
	ix = hx & 0x7fffffff;
	INSERT_WORDS(ax, ix, lx);

	if (ix < 0x3e200000) {	/* |x| < 0x1p-29 */
		if ((int)ax == 0) {
			return (1);
		}
	}

	hi = (float)ax;
	lo = ax - hi;
	lo = lo * (pi_lo + pi_hi) + hi * pi_lo;
	hi *= pi_hi;
	w = hi + lo;
	lo = (hi - w) + lo;
	hi = w;
	return (__kernel_cos(hi, lo));
}
