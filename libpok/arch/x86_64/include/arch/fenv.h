/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2004-2005 David Schultz <das@FreeBSD.ORG>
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
 * Modified by Kirill Brazhnikov, 2026-12-16: ported from FreeBSD
 * lib/msun/x86/fenv.h (main, 2813ca7d2514) to libpok as <arch/fenv.h> of
 * x86_64, for <fenv.h>: only the types fenv_t and fexcept_t of amd64, the
 * exceptions, the rounding directions and FE_DFL_ENV are kept, with Doxygen
 * headers; the types are written with GCC's __UINT16_TYPE__ and
 * __UINT32_TYPE__, so that the header makes no other name visible; FE_DENORMAL,
 * which POSIX doesn't have, is left out of FE_ALL_EXCEPT and of the header, as
 * are femode_t, FE_DFL_MODE and the i386 code; the inline functions are
 * functions of libpok/libm/x86_64/fenv.c, and their masks, shifts and
 * instruction macros are in libpok/libm/x86_64/_fpmath.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_ARCH_FENV_H, so that an application
 * may use every other name.
 */

/*
 * The floating-point environment of x86_64 (the x87 unit and SSE), for
 * <fenv.h>: the types fenv_t and fexcept_t, the exceptions, the rounding
 * directions and the default environment FE_DFL_ENV (docs/SRQs/libm, chapter
 * "Floating-point environment: <fenv.h>").
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): it is part of
 * the <fenv.h> header of libpok's own mathematical library, so it defines the
 * standard names; the default environment has a name reserved to the
 * implementation, __fe_dfl_env, and the members of fenv_t have such names, so
 * that they take no name of the application. Its include guard is a name
 * reserved for the implementation, so that an application may use every other
 * name.
 */
#ifndef _LIBJET_ARCH_FENV_H
#define _LIBJET_ARCH_FENV_H

/**
 * @typename fexcept_t
 *
 * @description
 * The states of floating-point exception flags, as fegetexceptflag() stores
 * them and fesetexceptflag() sets them: the bits of the exceptions
 * (@p{FE_INVALID} ... @p{FE_INEXACT}) that are set. On x86_64 an unsigned
 * 16-bit integer; on arm64 an unsigned 64-bit integer.
 */
typedef __UINT16_TYPE__ fexcept_t;

/**
 * @name Floating-point exceptions
 * The exceptions of <fenv.h>: distinct bits, which the functions take
 * ORed together.
 * @{
 */

/**
 * @macroname FE_INVALID
 *
 * @description
 * The invalid operation exception: an operation without a meaningful result,
 * such as 0 / 0 or the square root of a negative number. On x86_64 its bit in
 * the x87 status word and in MXCSR, 0x01; on arm64 its bit in FPSR, 0x01.
 */
#define FE_INVALID 0x01

/**
 * @macroname FE_DIVBYZERO
 *
 * @description
 * The divide-by-zero exception: an exact infinite result from finite operands,
 * such as 1 / 0. On x86_64 its bit in the x87 status word and in MXCSR, 0x04;
 * on arm64 its bit in FPSR, 0x02.
 */
#define FE_DIVBYZERO 0x04

/**
 * @macroname FE_OVERFLOW
 *
 * @description
 * The overflow exception: a rounded result larger than the largest finite
 * number of its type. On x86_64 its bit in the x87 status word and in MXCSR,
 * 0x08; on arm64 its bit in FPSR, 0x04.
 */
#define FE_OVERFLOW 0x08

/**
 * @macroname FE_UNDERFLOW
 *
 * @description
 * The underflow exception: a result too small to be represented without loss as
 * a normal number of its type. On x86_64 its bit in the x87 status word and in
 * MXCSR, 0x10; on arm64 its bit in FPSR, 0x08.
 */
#define FE_UNDERFLOW 0x10

/**
 * @macroname FE_INEXACT
 *
 * @description
 * The inexact exception: a result that had to be rounded. On x86_64 its bit in
 * the x87 status word and in MXCSR, 0x20; on arm64 its bit in FPSR, 0x10.
 */
#define FE_INEXACT 0x20

/**
 * @macroname FE_ALL_EXCEPT
 *
 * @description
 * The bitwise OR of all the exceptions: @p{FE_DIVBYZERO}, @p{FE_INEXACT},
 * @p{FE_INVALID}, @p{FE_OVERFLOW} and @p{FE_UNDERFLOW}.
 */
#define FE_ALL_EXCEPT (FE_DIVBYZERO | FE_INEXACT | \
			 FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW)

/** @} */

/**
 * @name Rounding directions
 * The rounding directions of <fenv.h>: distinct values, which fegetround()
 * returns and fesetround() takes.
 * @{
 */

/**
 * @macroname FE_TONEAREST
 *
 * @description
 * Rounding to the nearest number, to the even one of two at the same distance.
 * On x86_64 the value of the rounding control field of the x87 control word
 * (bits 10 and 11) for it, 0; on arm64 the value of the field RMode of FPCR
 * (bits 22 and 23) for it, 0.
 */
#define FE_TONEAREST 0x0000

/**
 * @macroname FE_DOWNWARD
 *
 * @description
 * Rounding towards minus infinity. On x86_64 the value of the rounding control
 * field for it, 0x0400; on arm64 the value of RMode for it, 2 (written 0x2).
 */
#define FE_DOWNWARD 0x0400

/**
 * @macroname FE_UPWARD
 *
 * @description
 * Rounding towards plus infinity. On x86_64 the value of the rounding control
 * field for it, 0x0800; on arm64 the value of RMode for it, 1 (written 0x1).
 */
#define FE_UPWARD 0x0800

/**
 * @macroname FE_TOWARDZERO
 *
 * @description
 * Rounding towards zero. On x86_64 the value of the rounding control field for
 * it, 0x0c00; on arm64 the value of RMode for it, 3 (written 0x3).
 */
#define FE_TOWARDZERO 0x0c00

/** @} */

/**
 * @typename fenv_t
 *
 * @description
 * A floating-point environment: the rounding direction, the exception
 * flags and the masks of the exceptions, as fegetenv() and feholdexcept()
 * store it and fesetenv() and feupdateenv() set it. On x86_64 the
 * environment of the x87 unit, as fnstenv stores it, and MXCSR, the
 * control and status register of SSE; on arm64 an unsigned 64-bit integer,
 * FPCR in its upper 32 bits and FPSR in its lower 32 bits.
 */
typedef struct {
	struct {
		__UINT32_TYPE__	__control;
		__UINT32_TYPE__	__status;
		__UINT32_TYPE__	__tag;
		char		__other[16];
	} __x87;
	/**<
	 * x86_64: the environment of the x87 unit, 28 bytes as fnstenv
	 * stores it: the control word, the status word and the tag word,
	 * each in the lower 16 bits of a 32-bit field, then the address and
	 * the opcode of the last instruction and the address of its operand.
	 */
	__UINT32_TYPE__		__mxcsr; /**< x86_64: MXCSR. */
} fenv_t;

/** @prototypes */
extern const fenv_t __fe_dfl_env;
/** @endprototypes */

/**
 * @macroname FE_DFL_ENV
 *
 * @description
 * A pointer to the default floating-point environment, @p{__fe_dfl_env}
 * (libpok/libm/x86_64/fenv.c and libpok/libm/arm64/fenv.c), the one each
 * process of a partition starts with: rounding to the nearest, every exception
 * flag clear and every exception masked. On x86_64 the x87 control word 0x037f
 * and MXCSR 0x1f80; on arm64 FPCR and FPSR 0.
 */
#define FE_DFL_ENV (&__fe_dfl_env)

#endif /* _LIBJET_ARCH_FENV_H */
