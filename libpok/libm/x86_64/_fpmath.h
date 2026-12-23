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
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: the macros of fenv.c: the masks
 * and shifts of the rounding direction and of the exceptions, the control words
 * of the default environment, and the x87 and SSE instructions, written anew.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: LDBL_MANH_SIZE and
 * LDBL_MANL_SIZE, from FreeBSD, and the macros of the long double functions
 * whose value depends on the format: LDBL_MANH_BITS and LDBL_INC_MANH (the
 * macros MANH_SIZE and INC_MANH of FreeBSD's s_ceill.c), LDBL_RINT_SHIFT (the
 * table shift of s_rintl.c) and MODFL_MASK (the macro MASK of s_modfl.c);
 * the types ldbl_manl_t and ldbl_manh_t (manl_t and manh_t of e_fmodl.c and
 * s_remquol.c), the macros LDBL_SET_NBIT and LDBL_HFRAC_BITS (SET_NBIT and
 * HFRAC_BITS of those files) and LDBL_FMA_SPLIT (the constant split of
 * s_fmal.c); LDBL_RNINT_SHIFT (the constant of FreeBSD's rnintl()) and the
 * thresholds of the inverse trigonometric functions (ASIN_LINEAR, ACOS_CONST,
 * ATAN_CONST and ATAN_LINEAR of FreeBSD's ld80/invtrig.h and ld128/invtrig.h);
 * the type ldbl_expl_tbl_t of the table of __k_expl() (the type of tbl of
 * FreeBSD's ld80/k_expl.h and ld128/k_expl.h). The type ldbl_logl_tbl_t of
 * the table T of logl() and LDBL_LOGL_L2I (the type of T and L2I of FreeBSD's
 * ld80/s_logl.c and ld128/s_logl.c).
 *
 * Modified by Kirill Brazhnikov, 2026-12-20: the thresholds of the inverse
 * hyperbolic functions (EXP_LARGE and EXP_TINY of FreeBSD's s_asinhl.c,
 * e_acoshl.c and e_atanhl.c) added to the bias, LDBL_INVHYP_LARGE and
 * LDBL_INVHYP_TINY.
 * Modified by Kirill Brazhnikov, 2026-12-23: the thresholds of erfl() and
 * erfcl() below which they return x + efx*x and 1 - x, LDBL_ERF_TINY and
 * LDBL_ERFC_TINY (the constants of FreeBSD's ld80/s_erfl.c and ld128/s_erfl.c,
 * those of erfcl() and of erfl() on arm64 corrected).
 */

/*
 * The fields of a long double on x86_64, the 80-bit extended format of the
 * x87 unit in 16 bytes, for libpok/libm/fpmath.h, and the macros of
 * libpok/libm/x86_64/fenv.c.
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

/**
 * @macroname LDBL_MANH_SIZE
 *
 * @description
 * The width of the field manh of ieee_l2bits_t, the upper bits of the
 * significand: 32 on x86_64, with the leading bit; 48 on arm64, without it.
 */
#define	LDBL_MANH_SIZE	32

/**
 * @macroname LDBL_MANL_SIZE
 *
 * @description
 * The width of the field manl of ieee_l2bits_t, the lower bits of the
 * significand: 32 on x86_64, 64 on arm64.
 */
#define	LDBL_MANL_SIZE	32

/**
 * @macroname LDBL_MANH_BITS
 *
 * @description
 * The number of bits of the significand that the field manh of
 * ieee_l2bits_t stands for, with the leading bit: @p{LDBL_MANH_SIZE} on
 * x86_64, where manh holds the leading bit; @p{LDBL_MANH_SIZE + 1} on arm64,
 * where the leading bit is implicit.
 */
#define	LDBL_MANH_BITS	LDBL_MANH_SIZE

/**
 * @macroname LDBL_INC_MANH
 *
 * @description
 * Adds @p c to the field manh of the ieee_l2bits_t @p u, carrying into the
 * exponent when manh wraps around: on x86_64 it then increments the exponent
 * and sets the leading bit of manh again (@p{1 << (LDBL_MANH_SIZE - 1)}), on
 * arm64 it increments the exponent.
 *
 * @params_macro
 * @row{u, @d{The ieee_l2bits_t.}}
 * @row{c, @d{The value to add to manh.}}
 * @endtable
 */
#define	LDBL_INC_MANH(u, c)	do {				\
	uint64_t o = (u).bits.manh;				\
	(u).bits.manh += (c);					\
	if ((u).bits.manh < o) {				\
		(u).bits.exp++;					\
		(u).bits.manh |= 1llu << (LDBL_MANH_SIZE - 1);	\
	}							\
} while (0)

/**
 * @macroname LDBL_RINT_SHIFT
 *
 * @description
 * 2 raised to the power @p{LDBL_MANT_DIG - 1}, as a float: from that magnitude
 * on, every long double is an integral value, so adding it to a smaller
 * number and subtracting it again rounds the number to an integral value in
 * the current rounding direction (rintl()): @p{0x1.0p63} on x86_64,
 * @p{0x1.0p112} on arm64.
 */
#define	LDBL_RINT_SHIFT	0x1.0p63F

/**
 * @macroname MODFL_MASK
 *
 * @description
 * A word of the type of the field manl of ieee_l2bits_t with every bit set,
 * from which modfl() takes the fractional bits of a field: 32 bits on x86_64,
 * 64 bits on arm64.
 */
#define	MODFL_MASK	((uint32_t)-1)

/**
 * @typename ldbl_manl_t
 *
 * @description
 * An unsigned integer that holds the field manl of ieee_l2bits_t, the lower
 * bits of the significand of a long double, with which fmodl() and remquol()
 * compute: uint32_t on x86_64, uint64_t on arm64.
 */
typedef uint32_t ldbl_manl_t;

/**
 * @typename ldbl_manh_t
 *
 * @description
 * An unsigned integer that holds the field manh of ieee_l2bits_t, the upper
 * bits of the significand of a long double, with its leading bit, with which
 * fmodl() and remquol() compute: uint32_t on x86_64, uint64_t on arm64 (whose
 * leading bit is bit 48).
 */
typedef uint32_t ldbl_manh_t;

/**
 * @macroname LDBL_SET_NBIT
 *
 * @description
 * The field manh of a long double with its leading bit: @p hx itself on
 * x86_64, where manh holds the leading bit; @p hx with bit
 * @p{LDBL_MANH_SIZE} set on arm64, where the leading bit is implicit.
 *
 * @params_macro
 * @row{hx, @d{The field manh of a normal long double.}}
 * @endtable
 */
#define	LDBL_SET_NBIT(hx)	(hx)

/**
 * @macroname LDBL_HFRAC_BITS
 *
 * @description
 * The number of the bit of the leading bit of the significand in the upper
 * part of the significand with that bit (@p{LDBL_SET_NBIT()}), the number of
 * fractional bits in that part: @p{LDBL_MANH_SIZE - 1} on x86_64,
 * @p{LDBL_MANH_SIZE} on arm64.
 */
#define	LDBL_HFRAC_BITS	(LDBL_MANH_SIZE - 1)

/**
 * @macroname LDBL_FMA_SPLIT
 *
 * @description
 * The factor with which fmal() splits a long double into two halves whose
 * products are exact (Dekker): 2 raised to the power of half the number of
 * bits of the significand, rounded up, plus 1: @p{0x1p32L + 1.0} on x86_64
 * (64 bits), @p{0x1p57L + 1.0} on arm64 (113 bits).
 */
#define	LDBL_FMA_SPLIT	(0x1p32L + 1.0)

/**
 * @macroname LDBL_RNINT_SHIFT
 *
 * @description
 * 1.5 times 2 raised to the power @p{LDBL_MANT_DIG - 1}, a long double:
 * adding it to a long double of magnitude less than 2 raised to the power
 * @p{LDBL_MANT_DIG - 2} and subtracting it again rounds that number to an
 * integral value in the current rounding direction, positive or negative,
 * the sum staying in the binade of the constant (rnintl() of FreeBSD's
 * math_private.h, for the argument reduction of sinl(), cosl() and tanl()):
 * @p{0x1.8p63L} on x86_64, @p{0x1.8p112L} on arm64.
 */
#define	LDBL_RNINT_SHIFT	0x1.8p63L

/**
 * @macroname LDBL_ASIN_LINEAR
 *
 * @description
 * The bits of the exponent (biased) below which asinl() returns its argument
 * x, whose arc sine is then x rounded: those of 2 raised to the power -32 on
 * x86_64, -56 on arm64, about half the bits of the significand.
 */
#define	LDBL_ASIN_LINEAR	(LDBL_EXP_BIAS - 32)

/**
 * @macroname LDBL_ACOS_CONST
 *
 * @description
 * The bits of the exponent (biased) below which acosl() returns pi/2, the arc
 * cosine of its argument rounded: those of 2 raised to the power -65 on
 * x86_64, -113 on arm64.
 */
#define	LDBL_ACOS_CONST	(LDBL_EXP_BIAS - 65)

/**
 * @macroname LDBL_ATAN_CONST
 *
 * @description
 * The bits of the exponent (biased) from which atanl() returns pi/2 with the
 * sign of its argument, the arc tangent of the argument rounded: those of 2
 * raised to the power 65 on x86_64, 113 on arm64.
 */
#define	LDBL_ATAN_CONST	(LDBL_EXP_BIAS + 65)

/**
 * @macroname LDBL_ATAN_LINEAR
 *
 * @description
 * The bits of the exponent (biased) below which atanl() returns its argument
 * x, whose arc tangent is then x rounded: those of 2 raised to the power -32
 * on x86_64, -56 on arm64.
 */
#define	LDBL_ATAN_LINEAR	(LDBL_EXP_BIAS - 32)

/**
 * @macroname LDBL_INVHYP_LARGE
 *
 * @description
 * The bits of the exponent (biased) from which asinhl() and acoshl() compute
 * log(2|x|) as logl(|x|) + ln 2, the square root of x*x + 1 or x*x - 1 being
 * |x| rounded: those of 2 raised to the power 34 on x86_64, 58 on arm64,
 * about half the bits of the significand.
 */
#define	LDBL_INVHYP_LARGE	(LDBL_EXP_BIAS + 34)

/**
 * @macroname LDBL_INVHYP_TINY
 *
 * @description
 * The bits of the exponent (biased) below which asinhl() and atanhl() return
 * their argument x, whose inverse hyperbolic sine or tangent is then x
 * rounded: those of 2 raised to the power -34 on x86_64, -58 on arm64.
 */
#define	LDBL_INVHYP_TINY	(LDBL_EXP_BIAS - 34)

/**
 * @macroname LDBL_ERF_TINY
 *
 * @description
 * The magnitude below which erfl() returns x + efx*x, the first term of its
 * series, the next one being less than a quarter of an ulp of the result: 2
 * raised to the power -34 on x86_64, -58 on arm64.
 */
#define	LDBL_ERF_TINY	0x1p-34L

/**
 * @macroname LDBL_ERFC_TINY
 *
 * @description
 * The magnitude below which erfcl() returns 1 - x, the rest of its series,
 * about 2x/sqrt(pi), being less than a quarter of an ulp of 1: 2 raised to the
 * power -67 on x86_64, -116 on arm64.
 */
#define	LDBL_ERFC_TINY	0x1p-67L

/**
 * @typename ldbl_expl_tbl_t
 *
 * @description
 * An entry of the table of __k_expl() (libpok/libm/ld80/expl.c and
 * ld128/expl.c): 2 raised to the power i/128, for i from 0 to 127, as the
 * sum of its upper bits hi and the rest lo: two doubles on x86_64 (hi with its
 * last bits 0), two long doubles on arm64 (hi of 88 bits).
 */
typedef struct {
	double	hi;	/**< x86_64: the upper bits of the power of 2. */
	double	lo;	/**< x86_64: the rest of the power of 2. */
} ldbl_expl_tbl_t;

/**
 * @typename ldbl_logl_tbl_t
 *
 * @description
 * An entry of the table T of logl(), log10l(), log2l() and log1pl()
 * (libpok/libm/ld80/logl.c and ld128/logl.c), for i from 0 to 128: G, the
 * inverse of 1 + i/128 rounded to 8 or 9 bits, and the natural logarithm of
 * 1/G as the sum F_hi + F_lo; F_lo is a double on x86_64, a long double on
 * arm64.
 */
typedef struct {
	float	G;	/**< x86_64: 1/(1 + i/128), rounded to 8 or 9 bits. */
	float	F_hi;	/**< x86_64: the natural logarithm of 1/G, rounded. */
	double	F_lo;	/**< x86_64: the next 53 bits of the logarithm. */
} ldbl_logl_tbl_t;

/**
 * @macroname LDBL_LOGL_L2I
 *
 * @description
 * The bit of the fraction of a long double, counted from the lowest bit of
 * the word that holds it (the field manh of ieee_l2bits_t on arm64, the whole
 * significand on x86_64), below which the 7 bits of the index of the table of
 * logl() begin: the number of bits of that word, 64 on x86_64 and 49 on arm64
 * (with the implicit bit), minus @p{LOGL_LOG2_INTERVALS}.
 */
#define	LDBL_LOGL_L2I	(64 - LOGL_LOG2_INTERVALS)


#include <arch/fenv.h>

/**
 * @macroname _ROUND_MASK
 *
 * @description
 * The bits of the rounding direction: on x86_64 the rounding control field of
 * the x87 control word, the bitwise OR of @p{FE_TONEAREST}, @p{FE_DOWNWARD},
 * @p{FE_UPWARD} and @p{FE_TOWARDZERO}; on arm64 the field RMode of FPCR shifted
 * down to bit 0, the same OR.
 */
#define	_ROUND_MASK	(FE_TONEAREST | FE_DOWNWARD | \
			 FE_UPWARD | FE_TOWARDZERO)

/**
 * @macroname _SSE_ROUND_SHIFT
 *
 * @description
 * The shift that moves the rounding control field of the x87 control word (bits
 * 10 and 11) to that of MXCSR (bits 13 and 14): 3.
 */
#define	_SSE_ROUND_SHIFT	3

/**
 * @macroname _SSE_EMASK_SHIFT
 *
 * @description
 * The shift that moves the exception flags of MXCSR (bits 0 to 5) to their
 * masks (bits 7 to 12): 7.
 */
#define	_SSE_EMASK_SHIFT	7

/**
 * @macroname __INITIAL_FPUCW__
 *
 * @description
 * The x87 control word of the default environment, the one after fninit: every
 * exception masked, a significand of 64 bits, rounding to the nearest (0x037f).
 */
#define	__INITIAL_FPUCW__	0x037F

/**
 * @macroname __INITIAL_MXCSR__
 *
 * @description
 * MXCSR of the default environment, the one after reset: every exception
 * masked, no flag set, rounding to the nearest (0x1f80).
 */
#define	__INITIAL_MXCSR__	0x1F80

/**
 * @macroname __fldcw
 *
 * @description
 * Loads the x87 control word from @p addr (fldcw).
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__fldcw(addr)	__asm__ __volatile__("fldcw %0" : : "m" (*(addr)))

/**
 * @macroname __fldenv
 *
 * @description
 * Loads the environment of the x87 unit from @p addr (fldenv).
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__fldenv(addr)	__asm__ __volatile__("fldenv %0" : : "m" (*(addr)))

/**
 * @macroname __fnstcw
 *
 * @description
 * Stores the x87 control word at @p addr (fnstcw).
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__fnstcw(addr)	__asm__ __volatile__("fnstcw %0" : "=m" (*(addr)))

/**
 * @macroname __fnstenv
 *
 * @description
 * Stores the environment of the x87 unit at @p addr (fnstenv), which then masks
 * every x87 exception.
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__fnstenv(addr)	__asm__ __volatile__("fnstenv %0" : "=m" (*(addr)))

/**
 * @macroname __fnstsw
 *
 * @description
 * Stores the x87 status word at @p addr (fnstsw).
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__fnstsw(addr)	__asm__ __volatile__("fnstsw %0" : "=m" (*(addr)))

/**
 * @macroname __ldmxcsr
 *
 * @description
 * Loads MXCSR from @p addr (ldmxcsr).
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__ldmxcsr(addr)	__asm__ __volatile__("ldmxcsr %0" : : "m" (*(addr)))

/**
 * @macroname __stmxcsr
 *
 * @description
 * Stores MXCSR at @p addr (stmxcsr).
 *
 * @params_macro
 * @row{addr, @d{The address of the operand in memory.}}
 * @endtable
 */
#define	__stmxcsr(addr)	__asm__ __volatile__("stmxcsr %0" : "=m" (*(addr)))

/**
 * @macroname __fldenvx
 *
 * @description
 * Loads the environment of the x87 unit from the object @p env (fldenv),
 * telling the compiler that it changes the x87 registers: the tag word that it
 * loads may empty them.
 *
 * @params_macro
 * @row{env, @d{The environment, an object (not its address).}}
 * @endtable
 */
#define	__fldenvx(env)	__asm__ __volatile__("fldenv %0" : : "m" (env) \
				: "st", "st(1)", "st(2)", "st(3)", "st(4)", \
				  "st(5)", "st(6)", "st(7)")

/**
 * @macroname __fnclex
 *
 * @description
 * Clears the exception flags of the x87 unit (fnclex).
 */
#define	__fnclex()	__asm__ __volatile__("fnclex")

/**
 * @macroname __fwait
 *
 * @description
 * Waits for the x87 unit, which then takes the unmasked exceptions that are
 * pending (fwait).
 */
#define	__fwait()	__asm__ __volatile__("fwait")

#endif /* !_LIBM_X86_64_FPMATH_H_ */
