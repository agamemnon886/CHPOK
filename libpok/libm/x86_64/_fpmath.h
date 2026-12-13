/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2002, 2003 David Schultz <das@FreeBSD.ORG>
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: ported from FreeBSD
 * lib/libc/amd64/_fpmath.h (main, 2813ca7d2514) to libpok's mathematical
 * library (libpok/libm/x86_64): the union is a typedef without a tag
 * (ieee_l2bits_t), with a Doxygen header and member comments, and the bit
 * fields of 64 bits are uint64_t; LDBL_MANH_SIZE, LDBL_MANL_SIZE and
 * LDBL_TO_ARRAY32, which no file uses yet, are left out.
 */

/*
 * The fields of a long double on x86_64, the 80-bit extended format of the
 * x87 unit in 16 bytes, for libpok/libm/fpmath.h.
 */
#ifndef _LIBM_X86_64_FPMATH_H_
#define _LIBM_X86_64_FPMATH_H_

#include <stdint.h>

/**
 * @typename ieee_l2bits_t
 *
 * @description
 * A long double and its fields, to read them without pointer casts. On
 * x86_64 (libpok/libm/x86_64/_fpmath.h) it is the 80-bit extended format,
 * whose 64-bit significand has an explicit leading bit, in 16 bytes; on
 * arm64 (libpok/libm/arm64/_fpmath.h), the IEEE 754 binary128 format, whose
 * 113-bit significand has an implicit leading bit.
 */
typedef union {
	long double	e; /**< x86_64: the long double. */
	struct {
		unsigned int	manl	:32;
		unsigned int	manh	:32;
		unsigned int	exp	:15;
		unsigned int	sign	:1;
		unsigned int	junkl	:16;
		unsigned int	junkh	:32;
	} bits;
	/**<
	 * x86_64: its fields, from the least significant bit: manl, the lower
	 * 32 bits of the significand; manh, its upper 32 bits, with the
	 * leading bit; exp, the 15 bits of the biased exponent; sign, the sign
	 * bit; junkl and junkh, the 48 bits of padding.
	 */
	struct {
		uint64_t	man	:64;
		unsigned int	expsign	:16;
		uint64_t	junk	:48;
	} xbits;
	/**<
	 * x86_64: the same bits in other fields: man, the 64 bits of the
	 * significand; expsign, the exponent and the sign; junk, the padding.
	 */
} ieee_l2bits_t;

/**
 * @macroname LDBL_NBIT
 *
 * @description
 * The leading bit of the significand of a long double in the field manh of
 * ieee_l2bits_t: @p{0x80000000} on x86_64, whose format has an explicit
 * leading bit; 0 on arm64, whose format has none.
 */
#define	LDBL_NBIT	0x80000000

/**
 * @macroname mask_nbit_l
 *
 * @description
 * Clears the leading bit of the significand of a long double in a
 * ieee_l2bits_t, so that the significand reads as in the formats with an
 * implicit leading bit: clears @p{LDBL_NBIT} in the field manh on x86_64,
 * does nothing on arm64.
 *
 * @params_macro
 * @row{u, @d{The ieee_l2bits_t.}}
 * @endtable
 */
#define	mask_nbit_l(u)	((u).bits.manh &= ~LDBL_NBIT)

#endif /* !_LIBM_X86_64_FPMATH_H_ */
