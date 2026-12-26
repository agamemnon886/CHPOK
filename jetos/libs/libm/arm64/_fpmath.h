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
 * (ieee_l2bits_t), documented with its x86_64 definition, and the bit fields of
 * 64 bits are uint64_t; LDBL_IMPLICIT_NBIT, LDBL_MANH_SIZE, LDBL_MANL_SIZE and
 * LDBL_TO_ARRAY32, which no file uses yet, are left out.
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: the macros of fenv.c: the masks
 * and shifts of FPCR and FPSR, from FreeBSD lib/msun/aarch64/fenv.h, and its
 * instructions, written anew.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: LDBL_MANH_SIZE and
 * LDBL_MANL_SIZE, from FreeBSD, and the macros of the long double functions
 * whose value depends on the format: LDBL_MANH_BITS and LDBL_INC_MANH (the
 * macros MANH_SIZE and INC_MANH of FreeBSD's s_ceill.c), LDBL_RINT_SHIFT (the
 * table shift of s_rintl.c) and MODFL_MASK (the macro MASK of s_modfl.c);
 * the types ldbl_manl_t and ldbl_manh_t (manl_t and manh_t of e_fmodl.c and
 * s_remquol.c), the macros LDBL_SET_NBIT and LDBL_HFRAC_BITS (SET_NBIT and
 * HFRAC_BITS of those files), LDBL_FMA_SPLIT (the constant split of
 * s_fmal.c), LDBL_RNINT_SHIFT (the constant of FreeBSD's rnintl()) and the
 * thresholds of the inverse trigonometric functions (ASIN_LINEAR, ACOS_CONST,
 * ATAN_CONST and ATAN_LINEAR of FreeBSD's ld128/invtrig.h), documented with
 * their x86_64 definitions; the type ldbl_expl_tbl_t of the table of
 * __k_expl() (the type of tbl of FreeBSD's ld128/k_expl.h), documented with
 * its x86_64 definition. The type ldbl_logl_tbl_t of the table T of logl()
 * and LDBL_LOGL_L2I (the type of T and L2I of FreeBSD's ld128/s_logl.c),
 * documented with their x86_64 definitions. The type ieee_quad_shape_type of
 * FreeBSD's math_private.h, with its view parts32 only, for powl().
 *
 * Modified by Kirill Brazhnikov, 2026-12-20: the thresholds of the inverse
 * hyperbolic functions (EXP_LARGE and EXP_TINY of FreeBSD's s_asinhl.c,
 * e_acoshl.c and e_atanhl.c) added to the bias, LDBL_INVHYP_LARGE and
 * LDBL_INVHYP_TINY.
 * Modified by Kirill Brazhnikov, 2026-12-23: the thresholds of erfl() and
 * erfcl() below which they return x + efx*x and 1 - x, LDBL_ERF_TINY and
 * LDBL_ERFC_TINY (the constants of FreeBSD's ld80/s_erfl.c and ld128/s_erfl.c,
 * those of erfcl() and of erfl() on arm64 corrected).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: _ROUND_MASK, the same on x86_64,
 * is moved to fpmath.h; <fenv.h>, which has FE_ALL_EXCEPT now, is included
 * instead of <arch/fenv.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/libm/arm64/_fpmath.h; the comments name the files by their new places.
 */

/*
 * The fields of a long double on arm64, the IEEE 754 binary128 format, for
 * jetos/libs/libm/fpmath.h, and the macros of jetos/libs/libm/arm64/fenv.c.
 */
#ifndef _LIBM_ARM64_FPMATH_H_
#define _LIBM_ARM64_FPMATH_H_

#include <stdint.h>

/*
 * A long double and its fields.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h):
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
 * Documented with its x86_64 definition: jetos/libs/libm/x86_64/_fpmath.h.
 */
#define	LDBL_NBIT	0

/*
 * Clears the leading bit of the significand: nothing to do.
 *
 * Documented with its x86_64 definition: jetos/libs/libm/x86_64/_fpmath.h.
 */
#define	mask_nbit_l(u)	((void)0)

/*
 * The width of the field manh.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_MANH_SIZE	48

/*
 * The width of the field manl.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_MANL_SIZE	64

/*
 * The bits of the significand that manh stands for, with the implicit
 * leading bit.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_MANH_BITS	(LDBL_MANH_SIZE + 1)

/*
 * Adds c to manh, carrying into the exponent.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_INC_MANH(u, c)	do {				\
	uint64_t o = (u).bits.manh;				\
	(u).bits.manh += (c);					\
	if ((u).bits.manh < o) {				\
		(u).bits.exp++;					\
	}							\
} while (0)

/*
 * 2 raised to the power LDBL_MANT_DIG - 1, as a float.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_RINT_SHIFT	0x1.0p112F

/*
 * A word of the type of manl with every bit set.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	MODFL_MASK	((uint64_t)-1)

/*
 * The type of the lower bits of the significand.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
typedef uint64_t ldbl_manl_t;

/*
 * The type of the upper bits of the significand.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
typedef uint64_t ldbl_manh_t;

/*
 * The upper bits of the significand with the leading bit.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_SET_NBIT(hx)	((hx) | (1ULL << LDBL_MANH_SIZE))

/*
 * The number of fractional bits of the upper part of the significand.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_HFRAC_BITS	LDBL_MANH_SIZE

/*
 * The factor that splits a long double in fmal().
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_FMA_SPLIT	(0x1p57L + 1.0)

/*
 * 1.5 times 2 raised to the power LDBL_MANT_DIG - 1, which rounds a long
 * double to an integral value when it is added and subtracted.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_RNINT_SHIFT	0x1.8p112L

/*
 * The exponent below which asinl() returns its argument.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_ASIN_LINEAR	(LDBL_EXP_BIAS - 56)

/*
 * The exponent below which acosl() returns pi/2.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_ACOS_CONST	(LDBL_EXP_BIAS - 113)

/*
 * The exponent from which atanl() returns pi/2.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_ATAN_CONST	(LDBL_EXP_BIAS + 113)

/*
 * The exponent below which atanl() returns its argument.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_ATAN_LINEAR	(LDBL_EXP_BIAS - 56)

/*
 * The exponent from which asinhl() and acoshl() compute log(2|x|).
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_INVHYP_LARGE	(LDBL_EXP_BIAS + 58)

/*
 * The exponent below which asinhl() and atanhl() return their argument.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_INVHYP_TINY	(LDBL_EXP_BIAS - 58)

/*
 * The magnitude below which erfl() returns x + efx*x.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_ERF_TINY	0x1p-58L

/*
 * The magnitude below which erfcl() returns 1 - x.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_ERFC_TINY	0x1p-116L

/*
 * An entry of the table of __k_expl().
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
typedef struct {
	long double	hi;	/**< arm64: the upper bits of the power of 2. */
	long double	lo;	/**< arm64: the rest of the power of 2. */
} ldbl_expl_tbl_t;

/*
 * An entry of the table T of logl().
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
typedef struct {
	/** arm64: 1/(1 + i/128), rounded to 8 or 9 bits. */
	float		G;
	/** arm64: the natural logarithm of 1/G, rounded. */
	float		F_hi;
	/** arm64: the next 113 bits of the logarithm. */
	long double	F_lo;
} ldbl_logl_tbl_t;

/*
 * The bit of the field manh below which the index of the table of logl()
 * begins.
 *
 * Documented with its x86_64 definition (jetos/libs/libm/x86_64/_fpmath.h).
 */
#define	LDBL_LOGL_L2I	(49 - LOGL_LOG2_INTERVALS)

/**
 * @typename ieee_quad_shape_type
 *
 * @description
 * A binary128 long double (arm64) and its four 32-bit words, the least
 * significant first, for powl() (jetos/libs/libm/ld128/powl.c): the word mswhi
 * holds the sign, the 15 bits of the exponent and the upper 16 bits of the
 * fraction. Only on arm64; the long double of x86_64 has other fields
 * (ieee_l2bits_t).
 */
typedef union {
	long double	value;	/**< arm64: the long double. */
	struct {
		uint32_t	lswlo;	/* the lowest 32 bits of the fraction */
		uint32_t	lswhi;	/* the next 32 bits */
		uint32_t	mswlo;	/* the next 32 bits */
		uint32_t	mswhi;	/* sign, exponent, upper 16 bits */
	} parts32;
	/**< arm64: its 32-bit words, the least significant first. */
} ieee_quad_shape_type;


#include <fenv.h>

/**
 * @macroname _ROUND_SHIFT
 *
 * @description
 * The place of the field RMode, the rounding direction, in FPCR: bit 22.
 */
#define	_ROUND_SHIFT	22

/**
 * @macroname _FPUSW_SHIFT
 *
 * @description
 * The shift that moves the exception flags of FPSR (bits 0 to 4) to the bits
 * that enable their traps in FPCR (bits 8 to 12): 8.
 */
#define	_FPUSW_SHIFT	8

/**
 * @macroname _ENABLE_MASK
 *
 * @description
 * The bits of FPCR that enable the traps of the exceptions: @p{FE_ALL_EXCEPT}
 * shifted by @p{_FPUSW_SHIFT}.
 */
#define	_ENABLE_MASK	(FE_ALL_EXCEPT << _FPUSW_SHIFT)

/**
 * @macroname _FENV_FPCR_SHIFT
 *
 * @description
 * The place of FPCR in a fenv_t: its upper 32 bits.
 */
#define	_FENV_FPCR_SHIFT	32

/**
 * @macroname __mrs_fpcr
 *
 * @description
 * Reads FPCR, the floating-point control register, into @p r (mrs).
 *
 * @params_macro
 * @row{r, @d{The unsigned 64-bit object that receives or gives the register.}}
 * @endtable
 */
#define	__mrs_fpcr(r)	__asm__ __volatile__("mrs %0, fpcr" : "=r" (r))

/**
 * @macroname __msr_fpcr
 *
 * @description
 * Writes @p r to FPCR (msr).
 *
 * @params_macro
 * @row{r, @d{The unsigned 64-bit object that receives or gives the register.}}
 * @endtable
 */
#define	__msr_fpcr(r)	__asm__ __volatile__("msr fpcr, %0" : : "r" (r))

/**
 * @macroname __mrs_fpsr
 *
 * @description
 * Reads FPSR, the floating-point status register, into @p r (mrs).
 *
 * @params_macro
 * @row{r, @d{The unsigned 64-bit object that receives or gives the register.}}
 * @endtable
 */
#define	__mrs_fpsr(r)	__asm__ __volatile__("mrs %0, fpsr" : "=r" (r))

/**
 * @macroname __msr_fpsr
 *
 * @description
 * Writes @p r to FPSR (msr).
 *
 * @params_macro
 * @row{r, @d{The unsigned 64-bit object that receives or gives the register.}}
 * @endtable
 */
#define	__msr_fpsr(r)	__asm__ __volatile__("msr fpsr, %0" : : "r" (r))

#endif /* !_LIBM_ARM64_FPMATH_H_ */
