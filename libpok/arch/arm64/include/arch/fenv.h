/*-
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
 * lib/msun/aarch64/fenv.h (main, 2813ca7d2514) to libpok as <arch/fenv.h> of
 * arm64, for <fenv.h>: only the types fenv_t and fexcept_t, the exceptions, the
 * rounding directions and FE_DFL_ENV are kept, documented with their x86_64
 * definitions; the types are written with GCC's __UINT64_TYPE__, so that the
 * header makes no other name visible; femode_t and FE_DFL_MODE are left out;
 * the inline functions are functions of libpok/libm/arm64/fenv.c, and their
 * masks, shifts and instruction macros are in libpok/libm/arm64/_fpmath.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_ARCH_FENV_H, so that an application
 * may use every other name.
 */

/*
 * The floating-point environment of arm64 (FPCR and FPSR), for <fenv.h>: the
 * types fenv_t and fexcept_t, the exceptions, the rounding directions and the
 * default environment FE_DFL_ENV (docs/SRQs/libm, chapter "Floating-point
 * environment: <fenv.h>").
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

/*
 * The states of floating-point exception flags.
 *
 * Documented with its x86_64 definition
 * (libpok/arch/x86_64/include/arch/fenv.h): the types defined for each
 * architecture have one header.
 */
typedef __UINT64_TYPE__ fexcept_t;

/*
 * The invalid operation exception: an operation without a meaningful result,
 * such as 0 / 0 or the square root of a negative number. On x86_64 its bit in
 * the x87 status word and in MXCSR, 0x01; on arm64 its bit in FPSR, 0x01.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_INVALID 0x00000001

/*
 * The divide-by-zero exception: an exact infinite result from finite operands,
 * such as 1 / 0. On x86_64 its bit in the x87 status word and in MXCSR, 0x04;
 * on arm64 its bit in FPSR, 0x02.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_DIVBYZERO 0x00000002

/*
 * The overflow exception: a rounded result larger than the largest finite
 * number of its type. On x86_64 its bit in the x87 status word and in MXCSR,
 * 0x08; on arm64 its bit in FPSR, 0x04.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_OVERFLOW 0x00000004

/*
 * The underflow exception: a result too small to be represented without loss as
 * a normal number of its type. On x86_64 its bit in the x87 status word and in
 * MXCSR, 0x10; on arm64 its bit in FPSR, 0x08.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_UNDERFLOW 0x00000008

/*
 * The inexact exception: a result that had to be rounded. On x86_64 its bit in
 * the x87 status word and in MXCSR, 0x20; on arm64 its bit in FPSR, 0x10.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_INEXACT 0x00000010

/*
 * The bitwise OR of all the exceptions: @p{FE_DIVBYZERO}, @p{FE_INEXACT},
 * @p{FE_INVALID}, @p{FE_OVERFLOW} and @p{FE_UNDERFLOW}.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_ALL_EXCEPT (FE_DIVBYZERO | FE_INEXACT | \
			 FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW)

/*
 * The rounding directions: not the bits of RMode in FPCR, which would make
 * FE_UPWARD and FE_DOWNWARD negative.
 */

/*
 * Rounding to the nearest number, to the even one of two at the same distance.
 * On x86_64 the value of the rounding control field of the x87 control word
 * (bits 10 and 11) for it, 0; on arm64 the value of the field RMode of FPCR
 * (bits 22 and 23) for it, 0.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_TONEAREST 0x0

/*
 * Rounding towards minus infinity. On x86_64 the value of the rounding control
 * field for it, 0x0400; on arm64 the value of RMode for it, 2 (written 0x2).
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_DOWNWARD 0x2

/*
 * Rounding towards plus infinity. On x86_64 the value of the rounding control
 * field for it, 0x0800; on arm64 the value of RMode for it, 1 (written 0x1).
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_UPWARD 0x1

/*
 * Rounding towards zero. On x86_64 the value of the rounding control field for
 * it, 0x0c00; on arm64 the value of RMode for it, 3 (written 0x3).
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_TOWARDZERO 0x3

/*
 * A floating-point environment: FPCR in its upper 32 bits and FPSR in its
 * lower 32 bits.
 *
 * Documented with its x86_64 definition
 * (libpok/arch/x86_64/include/arch/fenv.h): the types defined for each
 * architecture have one header.
 */
typedef __UINT64_TYPE__ fenv_t;

/** @prototypes */
extern const fenv_t __fe_dfl_env;
/** @endprototypes */

/*
 * A pointer to the default floating-point environment, __fe_dfl_env.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/fenv.h.
 */
#define FE_DFL_ENV (&__fe_dfl_env)

#endif /* _LIBJET_ARCH_FENV_H */
