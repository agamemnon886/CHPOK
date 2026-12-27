/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2003 Mike Barcroft <mike@FreeBSD.org>
 * Copyright (c) 2002 David Schultz <das@FreeBSD.ORG>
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
 * lib/libc/include/fpmath.h (main, 2813ca7d2514) to libpok's mathematical
 * library, as its private header: x86_64 and arm64 are little endian, so the
 * branches for big endian and for the word order are left out; the unions
 * are typedefs without a tag (ieee_f2bits_t, ieee_d2bits_t), with Doxygen
 * headers and member comments; DBL_MANH_SIZE and DBL_MANL_SIZE, which no
 * file uses yet, are left out; the union of a long double comes from the
 * _fpmath.h of the architecture (libpok/libm/x86_64, libpok/libm/arm64).
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: _ROUND_MASK, for fenv.c, is moved
 * here from the _fpmath.h of x86_64 and that of arm64, which defined it in the
 * same way.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The fields of the IEEE 754 formats, for the functions of libm that read the
 * sign, the exponent and the significand of a float, a double or a long double
 * (the classification functions, s_isnan.c, s_isinf.c, ...). The long double,
 * whose format differs on x86_64 and arm64, is in the _fpmath.h of each
 * architecture.
 */
#ifndef _FPMATH_H_
#define _FPMATH_H_

#include <fenv.h>
#include "_fpmath.h"

/**
 * @macroname _ROUND_MASK
 *
 * @description
 * The bits of the rounding direction, the bitwise OR of @p{FE_TONEAREST},
 * @p{FE_DOWNWARD}, @p{FE_UPWARD} and @p{FE_TOWARDZERO}: on x86_64 the rounding
 * control field of the x87 control word, on arm64 the field RMode of FPCR
 * shifted down to bit 0.
 */
#define	_ROUND_MASK	(FE_TONEAREST | FE_DOWNWARD | \
			 FE_UPWARD | FE_TOWARDZERO)

/**
 * @typename ieee_f2bits_t
 *
 * @description
 * A float and its fields in the IEEE 754 binary32 format, to read them
 * without pointer casts.
 */
typedef union {
	float	f; /**< The float. */
	struct {
		unsigned int	man	:23;
		unsigned int	exp	:8;
		unsigned int	sign	:1;
	} bits;
	/**<
	 * Its fields, from the least significant bit: man, the 23 bits of
	 * the significand after its leading bit; exp, the 8 bits of the
	 * biased exponent; sign, the sign bit.
	 */
} ieee_f2bits_t;

/**
 * @typename ieee_d2bits_t
 *
 * @description
 * A double and its fields in the IEEE 754 binary64 format, to read them
 * without pointer casts.
 */
typedef union {
	double	d; /**< The double. */
	struct {
		unsigned int	manl	:32;
		unsigned int	manh	:20;
		unsigned int	exp	:11;
		unsigned int	sign	:1;
	} bits;
	/**<
	 * Its fields, from the least significant bit: manl, the lower 32 bits
	 * of the significand; manh, its upper 20 bits after its leading bit;
	 * exp, the 11 bits of the biased exponent; sign, the sign bit.
	 */
} ieee_d2bits_t;

#endif /* !_FPMATH_H */
