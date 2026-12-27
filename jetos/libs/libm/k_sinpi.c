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
 * lib/msun/src/s_sinpi.c and k_sinpi.h (main, 2813ca7d2514): __kernel_sinpi()
 * is the part of sinpi() for a magnitude less than 1/4, with the kernel of
 * k_sinpi.h written in it (its _2sumF() written out, double_t as double), for
 * neg_gam() of tgamma.c; the file and the function have Doxygen headers, with
 * their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__kernel_sinpi()} of libm (FreeBSD msun): the sine of pi
 * times x for a magnitude of x less than 1/4.
 */

#include "math_private.h"

static const double
pi_hi = 3.1415926814079285e+00,	/* 0x400921fb 0x58000000 */
pi_lo = -2.7818135228334233e-08;	/* 0xbe5dde97 0x3dcb3b3a */

/**
 * @funcname __kernel_sinpi
 *
 * @description
 * Computes the sine of pi times x for a magnitude of x less than 1/4, as
 * FreeBSD's sinpi() does there: pi times x is computed in two parts (pi as
 * pi_hi + pi_lo, x split into 24 high bits and the rest) and passed to
 * @p{__kernel_sin()}; a magnitude less than 2 raised to the power -29 is scaled
 * by 2 raised to the power 53, so that a subnormal x loses no bits. neg_gam()
 * of tgamma.c calls it for the reflection formula.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument, of magnitude less than 1/4.}
 * @endtable
 *
 * @return The sine of pi times x.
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
 * @row{hi, double, The high part of pi times x}
 * @row{lo, double, The low part of pi times x}
 * @row{s, double, The sine of pi times the magnitude of x}
 * @row{hx, uint32_t, The high word of x}
 * @row{ix, uint32_t, The high word of x without its sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}: If @p x is not zero and its
 *   magnitude is less than 1/4, @p{__kernel_sinpi()} shall return the sine of
 *   pi times @p x within 1 ulp of the exact value when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02,
 *     LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03, LLRQ_LIBM_K_SINPI___KERNEL_SINPI_04,
 *     LLRQ_LIBM_K_SINPI___KERNEL_SINPI_05}
 * - @hlrid{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}: If @p x is +0 or -0,
 *   @p{__kernel_sinpi()} shall return @p x.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}: If @p ix, the high word of
 *   @p x without its sign bit, is less than @p{0x3e200000} and @p x is equal to
 *   0, @p{__kernel_sinpi()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 * - @llrid{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}: If @p ix is less than
 *   @p{0x3e200000} and @p x is not equal to 0, @p{__kernel_sinpi()} shall set
 *   @p hi to the double whose high word is @p hx, the high word of @p x, and
 *   whose low word is 0, times @p{0x1p53}, @p lo to @p{x * 0x1p53 - hi} and
 *   @p s to @p{(pi_lo + pi_hi) * lo + pi_lo * hi + pi_hi * hi}, and return
 *   @p{s * 0x1p-53}.
 *   @traced_from{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}
 * - @llrid{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}: If @p ix is at least
 *   @p{0x3e200000}, @p{__kernel_sinpi()} shall set @p hi to @p ax, the
 *   magnitude of @p x, converted to a float, @p lo to @p{(ax - hi) * (pi_lo +
 *   pi_hi) + hi * pi_lo} and @p hi to @p{hi * pi_hi}, then @p hi and @p lo to
 *   their sum rounded and its error, and set @p s to the result of
 *   @p{__kernel_sin()} called once with @p hi, @p lo and 1.
 *   @traced_from{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}
 * - @llrid{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_04}: If @p ix is at least
 *   @p{0x3e200000} and the sign bit of @p hx is set, @p{__kernel_sinpi()} shall
 *   return @p{-s}.
 *   @traced_from{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}
 * - @llrid{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_05}: If @p ix is at least
 *   @p{0x3e200000} and the sign bit of @p hx is not set, @p{__kernel_sinpi()}
 *   shall return @p s.
 *   @traced_from{HLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_01},
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02},
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_01},
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02},
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 3. Use the macro @p INSERT_WORDS() with the arguments @p ax, @p ix and @p lx.
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 4. If @p ix is less than @p{0x3e200000}:
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_01},
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 *    1. If @p x is equal to @p 0: @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_01}
 *       1. Return @p{(x)}.
 *    2. Use the macro @p INSERT_WORDS() with the arguments @p hi, @p hx and
 *       @p 0. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 *    3. Multiply @p hi by @p{0x1p53}.
 *       @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 *    4. Set @p lo to @p{x * 0x1p53 - hi}.
 *       @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 *    5. Set @p s to @p{(pi_lo + pi_hi) * lo + pi_lo * hi + pi_hi * hi}.
 *       @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 *    6. Return @p{(s * 0x1p-53)}. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_02}
 * 5. Set @p hi to @p{(float)ax}. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 6. Set @p lo to @p{ax - hi}. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 7. Set @p lo to @p{lo * (pi_lo + pi_hi) + hi * pi_lo}.
 *    @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 8. Multiply @p hi by @p{pi_hi}. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 9. Set @p s to @p{hi + lo}. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 10. Set @p lo to @p{(hi - s) + lo}.
 *     @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 11. Set @p hi to @p s. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 12. Call @p{__kernel_sin()} with the arguments @p hi, @p lo and @p 1, and
 *     store the result in @p s. @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_03}
 * 13. If @p{(hx & 0x80000000)} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_04}
 *     1. Return @p{-s}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_K_SINPI___KERNEL_SINPI_05}
 *     1. Return @p s.
 *
 * @calls
 * - `__kernel_sin()`
 */
double
__kernel_sinpi(double x)
{
	double ax, hi, lo, s;
	uint32_t hx, ix, lx;

	EXTRACT_WORDS(hx, lx, x);
	ix = hx & 0x7fffffff;
	INSERT_WORDS(ax, ix, lx);

	if (ix < 0x3e200000) {	/* |x| < 0x1p-29 */
		if (x == 0) {
			return (x);
		}
		/*
		 * To avoid issues with subnormal values,
		 * scale the computation and rescale on 
		 * return.
		 */
		INSERT_WORDS(hi, hx, 0);
		hi *= 0x1p53;
		lo = x * 0x1p53 - hi;
		s = (pi_lo + pi_hi) * lo + pi_lo * hi +
		    pi_hi * hi;
		return (s * 0x1p-53);
	}

	hi = (float)ax;
	lo = ax - hi;
	lo = lo * (pi_lo + pi_hi) + hi * pi_lo;
	hi *= pi_hi;
	s = hi + lo;
	lo = (hi - s) + lo;
	hi = s;
	s = __kernel_sin(hi, lo, 1);
	if ((hx & 0x80000000) != 0) {
		return -s;
	} else {
		return s;
	}
}
