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
 * Modified by Kirill Brazhnikov, 2026-12-23: from FreeBSD
 * lib/msun/ld80/s_sinpil.c and k_sinpil.h (main, 2813ca7d2514):
 * __kernel_sinpil() is the part of sinpil() for a magnitude less than 1/4, with
 * the kernel of k_sinpil.h written in it (its _2sumF() written out), for
 * neg_gam() of ld80/tgammal.c; ENTERI() and RETURNI(), which do nothing on
 * x86_64 but return, are left out (a plain return); the constants of LD80C()
 * and their macros (pi_hi and pi_lo) are long doubles initialised with the
 * decimal values, which is what LD80C() gives on x86_64; the file and the
 * function have Doxygen headers, with their requirements.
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
 * @p{__kernel_sinpil()} of libm for the long double of x86_64
 * (FreeBSD msun): the sine of pi times x for a magnitude of x less than 1/4.
 */

#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double
pi_hi = 3.14159265346825122833e+00L,
pi_lo = 1.21542010130123852029e-10L;

/**
 * @funcname __kernel_sinpil
 *
 * @description
 * Computes the sine of pi times x for a magnitude of x less than 1/4, for the
 * long double of x86_64 (the 80-bit extended format, whose leading bit is
 * explicit), as FreeBSD's sinpil() does there: pi times x is computed in two
 * parts (pi as pi_hi + pi_lo, x split into 24 high bits and the rest) and
 * passed to @p{__kernel_sinl()}; a magnitude less than 2 raised to the power
 * -34 is scaled by 2 raised to the power 63, so that a subnormal x loses no
 * bits. neg_gam() of ld80/tgammal.c calls it for the reflection formula.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, of magnitude less than 1/4.}
 * @endtable
 *
 * @return The sine of pi times x.
 *
 * @globals
 * @table
 * @row{pi_hi, const long double, pi rounded to its 32 high bits}
 * @row{pi_lo, const long double, pi minus pi_hi, rounded}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, long double, The magnitude of x}
 * @row{hi, long double, The high part of pi times x}
 * @row{lo, long double, The low part of pi times x}
 * @row{s, long double, The sine of pi times the magnitude of x}
 * @row{lx, uint64_t, The significand of x}
 * @row{hx, uint16_t, The bits of the sign and the exponent of x}
 * @row{ix, uint16_t, The bits of the exponent of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}: If @p x is not zero and its
 *   magnitude is less than 1/4, @p{__kernel_sinpil()} shall return the sine of
 *   pi times @p x within 1 ulp of the exact value when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02,
 *     LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03,
 *     LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_04,
 *     LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_05}
 * - @hlrid{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}: If @p x is +0 or -0,
 *   @p{__kernel_sinpil()} shall return @p x.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}: If @p ix, the bits of the
 *   exponent of @p x, is less than @p{0x3fdd} and @p x is equal to 0,
 *   @p{__kernel_sinpil()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 * - @llrid{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}: If @p ix is less than
 *   @p{0x3fdd} and @p x is not equal to 0, @p{__kernel_sinpil()} shall set
 *   @p hi to the long double whose sign and exponent are @p hx and whose
 *   significand is that of @p x with its lower 32 bits 0, times @p{0x1p63L},
 *   @p lo to @p{x * 0x1p63L - hi} and @p s to @p{(pi_lo + pi_hi) * lo + pi_lo *
 *   hi + pi_hi * hi}, and return @p{s * 0x1p-63L}.
 *   @traced_from{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}
 * - @llrid{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}: If @p ix is at least
 *   @p{0x3fdd}, @p{__kernel_sinpil()} shall set @p hi to @p ax, the magnitude
 *   of @p x, converted to a float, @p lo to @p{(ax - hi) * (pi_lo + pi_hi) +
 *   hi * pi_lo} and @p hi to @p{hi * pi_hi}, then @p hi and @p lo to their sum
 *   rounded and its error, and set @p s to the result of @p{__kernel_sinl()}
 *   called once with @p hi, @p lo and 1.
 *   @traced_from{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}
 * - @llrid{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_04}: If @p ix is at least
 *   @p{0x3fdd} and the sign bit of @p hx is set, @p{__kernel_sinpil()} shall
 *   return @p{-s}.
 *   @traced_from{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}
 * - @llrid{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_05}: If @p ix is at least
 *   @p{0x3fdd} and the sign bit of @p hx is not set, @p{__kernel_sinpil()}
 *   shall return @p s.
 *   @traced_from{HLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}
 *
 * @design
 * 1. Use the macro @p{EXTRACT_LDBL80_WORDS()} with the arguments @p hx, @p lx
 *    and @p x. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01},
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02},
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 2. Set @p ix to @p{hx & 0x7fff}.
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01},
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02},
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 3. Use the macro @p{INSERT_LDBL80_WORDS()} with the arguments @p ax, @p ix
 *    and @p lx. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 4. If @p ix is less than @p{0x3fdd}:
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01},
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 *    1. If @p x is equal to @p 0:
 *       @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_01}
 *       1. Return @p{(x)}.
 *    2. Use the macro @p{INSERT_LDBL80_WORDS()} with the arguments @p hi, @p hx
 *       and @p{lx & 0xffffffff00000000ull}.
 *       @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 *    3. Multiply @p hi by @p{0x1p63L}.
 *       @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 *    4. Set @p lo to @p{x * 0x1p63L - hi}.
 *       @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 *    5. Set @p s to @p{(pi_lo + pi_hi) * lo + pi_lo * hi + pi_hi * hi}.
 *       @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 *    6. Return @p{(s * 0x1p-63L)}.
 *       @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_02}
 * 5. Set @p hi to @p{(float)ax}. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 6. Set @p lo to @p{ax - hi}. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 7. Set @p lo to @p{lo * (pi_lo + pi_hi) + hi * pi_lo}.
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 8. Multiply @p hi by @p{pi_hi}.
 *    @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 9. Set @p s to @p{hi + lo}. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 10. Set @p lo to @p{(hi - s) + lo}.
 *     @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 11. Set @p hi to @p s. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 12. Call @p{__kernel_sinl()} with the arguments @p hi, @p lo and @p 1, and
 *     store the result in @p s. @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_03}
 * 13. If @p{(hx & 0x8000)} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_04}
 *     1. Return @p{-s}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_K_SINPIL___KERNEL_SINPIL_05}
 *     1. Return @p s.
 *
 * @calls
 * - `__kernel_sinl()`
 */
long double
__kernel_sinpil(long double x)
{
	long double ax, hi, lo, s;
	uint64_t lx;
	uint16_t hx, ix;

	EXTRACT_LDBL80_WORDS(hx, lx, x);
	ix = hx & 0x7fff;
	INSERT_LDBL80_WORDS(ax, ix, lx);

	if (ix < 0x3fdd) {	/* |x| < 0x1p-34 */
		if (x == 0) {
			return (x);
		}
		INSERT_LDBL80_WORDS(hi, hx, lx & 0xffffffff00000000ull);
		hi *= 0x1p63L;
		lo = x * 0x1p63L - hi;
		s = (pi_lo + pi_hi) * lo + pi_lo * hi +
		    pi_hi * hi;
		return (s * 0x1p-63L);
	}

	hi = (float)ax;
	lo = ax - hi;
	lo = lo * (pi_lo + pi_hi) + hi * pi_lo;
	hi *= pi_hi;
	s = hi + lo;
	lo = (hi - s) + lo;
	hi = s;
	s = __kernel_sinl(hi, lo, 1);
	if ((hx & 0x8000) != 0) {
		return -s;
	} else {
		return s;
	}
}
