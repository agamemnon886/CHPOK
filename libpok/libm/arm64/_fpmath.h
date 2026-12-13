/*-
 * Copyright (c) 2002, 2003 David Schultz <das@FreeBSD.ORG>
 * Copyright (2) 2014 The FreeBSD Foundation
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
 * lib/libc/aarch64/_fpmath.h (main, 2813ca7d2514) to libpok's mathematical
 * library (libpok/libm/arm64): the union is a typedef without a tag
 * (ieee_l2bits_t), documented with its x86_64 definition, and the bit
 * fields of 64 bits are uint64_t; LDBL_IMPLICIT_NBIT, LDBL_MANH_SIZE,
 * LDBL_MANL_SIZE and LDBL_TO_ARRAY32, which no file uses yet, are left out.
 */

/*
 * The fields of a long double on arm64, the IEEE 754 binary128 format, for
 * libpok/libm/fpmath.h.
 */
#ifndef _LIBM_ARM64_FPMATH_H_
#define _LIBM_ARM64_FPMATH_H_

#include <stdint.h>

/*
 * A long double and its fields.
 *
 * Documented with its x86_64 definition (libpok/libm/x86_64/_fpmath.h):
 * the types defined for each architecture have one header.
 */
typedef union {
	long double	e; /**< arm64: the long double. */
	struct {
		uint64_t	manl	:64;
		uint64_t	manh	:48;
		unsigned int	exp	:15;
		unsigned int	sign	:1;
	} bits;
	/**<
	 * arm64: its fields, from the least significant bit: manl, the lower
	 * 64 bits of the significand; manh, its upper 48 bits after its
	 * leading bit; exp, the 15 bits of the biased exponent; sign, the sign
	 * bit.
	 */
	struct {
		uint64_t	manl	:64;
		uint64_t	manh	:48;
		unsigned int	expsign	:16;
	} xbits;
	/**<
	 * arm64: the same bits in other fields: manl and manh, the
	 * significand; expsign, the exponent and the sign.
	 */
} ieee_l2bits_t;

/*
 * The leading bit of the significand: none.
 *
 * Documented with its x86_64 definition: libpok/libm/x86_64/_fpmath.h.
 */
#define	LDBL_NBIT	0

/*
 * Clears the leading bit of the significand: nothing to do.
 *
 * Documented with its x86_64 definition: libpok/libm/x86_64/_fpmath.h.
 */
#define	mask_nbit_l(u)	((void)0)

#endif /* !_LIBM_ARM64_FPMATH_H_ */
