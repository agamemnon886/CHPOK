/*
 * Copyright (c) 2004-2005 David Schultz <das@FreeBSD.ORG>
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_FENV_H, so that an application may
 * use every other name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: FE_ALL_EXCEPT, __fe_dfl_env and
 * FE_DFL_ENV are moved here from the <arch/fenv.h> of x86_64 and that of arm64,
 * which defined them in the same way (ported from FreeBSD lib/msun/x86/fenv.h
 * and lib/msun/aarch64/fenv.h, main, 2813ca7d2514).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names a file of the
 * build with make instead of one of the build with SCons; moved from
 * libpok/include/fenv.h; the comments name the files by their new places; a
 * comment names the new place of the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a comment names the file that
 * has the options of the compiler now. The comments use the present names of
 * the libraries.
 */

/*
 * The <fenv.h> header of libm: the floating-point environment of the calling
 * process, its rounding direction, exception flags and masks
 * (jetos/libs/libm/docs, chapter "Floating-point environment:
 * <fenv.h>").
 *
 * The types, the exceptions and the rounding directions differ on x86_64 and
 * arm64: each architecture defines them in its <arch/fenv.h>
 * (jetos/libs/include/x86_64 and jetos/libs/include/arm64). A build has only
 * the directory of its own architecture on the include path (LIBS_CFLAGS and
 * PARTITION_CFLAGS in the top-level Makefile). The functions and the default
 * environment are in jetos/libs/libm/x86_64/fenv.c and
 * jetos/libs/libm/arm64/fenv.c.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <fenv.h> header of JetOS's own mathematical library (partitions are built
 * freestanding, without the system one), so it declares the standard names. The
 * default environment has a name reserved for the implementation, __fe_dfl_env,
 * so that it takes no name of the application. The include guard is a name
 * reserved for the implementation, so that an application may use every other
 * name.
 */
#ifndef _LIBJET_FENV_H
#define _LIBJET_FENV_H

#include <arch/fenv.h>

/**
 * @macroname FE_ALL_EXCEPT
 *
 * @description
 * The bitwise OR of all the exceptions: @p{FE_DIVBYZERO}, @p{FE_INEXACT},
 * @p{FE_INVALID}, @p{FE_OVERFLOW} and @p{FE_UNDERFLOW}.
 */
#define FE_ALL_EXCEPT (FE_DIVBYZERO | FE_INEXACT | \
			 FE_INVALID | FE_OVERFLOW | FE_UNDERFLOW)

/**
 * @macroname FE_DFL_ENV
 *
 * @description
 * A pointer to the default floating-point environment, @p{__fe_dfl_env}
 * (jetos/libs/libm/x86_64/fenv.c and jetos/libs/libm/arm64/fenv.c), the one
 * each process of a partition starts with: rounding to the nearest, every
 * exception flag clear and every exception masked. On x86_64 the x87 control
 * word 0x037f and MXCSR 0x1f80; on arm64 FPCR and FPSR 0.
 */
#define FE_DFL_ENV (&__fe_dfl_env)

/** @prototypes */
extern const fenv_t __fe_dfl_env;

int feclearexcept(int excepts);
int fegetexceptflag(fexcept_t *flagp, int excepts);
int fesetexceptflag(const fexcept_t *flagp, int excepts);
int feraiseexcept(int excepts);
int fetestexcept(int excepts);
int fegetround(void);
int fesetround(int rounding);
int fegetenv(fenv_t *envp);
int feholdexcept(fenv_t *envp);
int fesetenv(const fenv_t *envp);
int feupdateenv(const fenv_t *envp);
/** @endprototypes */

#endif /* _LIBJET_FENV_H */
