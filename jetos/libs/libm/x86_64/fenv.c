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
 * lib/msun/amd64/fenv.c (main, 2813ca7d2514) to libpok's mathematical library
 * (libpok/libm/x86_64/fenv.c), for <fenv.h>: the inline functions of
 * lib/msun/x86/fenv.h (__feclearexcept_int() and the others) are the bodies of
 * the functions that called them; every function that takes exceptions keeps
 * only their bits of FE_ALL_EXCEPT, so that other bits never reach the x87
 * status word or MXCSR (where they would change its masks or its rounding); the
 * parameter of fesetround() is rounding, which is no other external name;
 * fegetmode(), fesetmode(), __fe_dfl_mode and the extensions __feenableexcept()
 * and __fedisableexcept(), which POSIX doesn't have, are left out; the default
 * environment is written with __INITIAL_FPUCW__ and __INITIAL_MXCSR__ of
 * libpok/libm/x86_64/_fpmath.h; the file and the functions have Doxygen
 * headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: it includes fpmath.h, which has
 * _ROUND_MASK now and includes _fpmath.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The functions of <fenv.h> for x86_64, which read and write the x87 unit and
 * MXCSR: libm, from FreeBSD.
 */

#include <stdint.h>
#include <fenv.h>

#include "fpmath.h"

/*
 * The default floating-point environment, FE_DFL_ENV: the x87 control word
 * and MXCSR after reset, the x87 status word clear and every x87 register
 * empty (tag word 0xffff).
 */
const fenv_t __fe_dfl_env = {
	{ 0xffff0000 | __INITIAL_FPUCW__,
	  0xffff0000,
	  0xffffffff,
	  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff }
	},
	__INITIAL_MXCSR__
};

/**
 * @funcname feclearexcept
 *
 * @description
 * Clears the floating-point exception flags that @p excepts names.
 *
 * @params
 * @table
 * @row{excepts, int, [in] The exceptions, ORed together; its bits outside
 *   @p{FE_ALL_EXCEPT} are ignored.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{env, fenv_t, The environment of the x87 unit and MXCSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01}: @p{feclearexcept()} shall
 *   clear the floating-point exception flags that its argument names (its bits
 *   of @p{FE_INVALID}, @p{FE_DIVBYZERO}, @p{FE_OVERFLOW}, @p{FE_UNDERFLOW} and
 *   @p{FE_INEXACT}), leave the other flags and the rest of the environment as
 *   they are, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_001}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01,
 *     LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_02,
 *     LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01}: If @p excepts, with only
 *   its bits of @p{FE_ALL_EXCEPT} kept, is @p{FE_ALL_EXCEPT},
 *   @p{feclearexcept()} shall clear the exception flags of the x87 unit once
 *   with @p{__fnclex()}.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01}
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_02}: If @p excepts, with only
 *   its bits of @p{FE_ALL_EXCEPT} kept, is not @p{FE_ALL_EXCEPT},
 *   @p{feclearexcept()} shall store the environment of the x87 unit in
 *   @p{env.__x87} with @p{__fnstenv()}, clear the bits of @p excepts in its
 *   status word @p{env.__x87.__status} and load it back with @p{__fldenv()}.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01}
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}: @p{feclearexcept()} shall
 *   read MXCSR into @p{env.__mxcsr} with @p{__stmxcsr()}, clear in it the bits
 *   of @p excepts within @p{FE_ALL_EXCEPT}, write it back with @p{__ldmxcsr()}
 *   and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01},
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_02},
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}
 * 2. If @p excepts is equal to @p{FE_ALL_EXCEPT}:
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_01}
 *    1. Use the macro @p{__fnclex()}.
 * 3. Otherwise: @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_02}
 *    1. Use the macro @p{__fnstenv()} with the argument the address of
 *       @p{env.__x87}.
 *    2. Keep only the bits @p{~excepts} of @p{env.__x87.__status}.
 *    3. Use the macro @p{__fldenv()} with the argument the address of
 *       @p{env.__x87}.
 * 4. Use the macro @p{__stmxcsr()} with the argument the address of
 *    @p{env.__mxcsr}. @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}
 * 5. Keep only the bits @p{~excepts} of @p{env.__mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}
 * 6. Use the macro @p{__ldmxcsr()} with the argument the address of
 *    @p{env.__mxcsr}. @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}
 * 7. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FECLEAREXCEPT_03}
 *
 * @calls
 * None.
 */
int
feclearexcept(int excepts)
{
	fenv_t env;

	excepts &= FE_ALL_EXCEPT;
	if (excepts == FE_ALL_EXCEPT) {
		__fnclex();
	} else {
		__fnstenv(&env.__x87);
		env.__x87.__status &= ~excepts;
		__fldenv(&env.__x87);
	}
	__stmxcsr(&env.__mxcsr);
	env.__mxcsr &= ~excepts;
	__ldmxcsr(&env.__mxcsr);
	return (0);
}

/**
 * @funcname fegetexceptflag
 *
 * @description
 * Stores the states of the floating-point exception flags that @p excepts names
 * at @p flagp.
 *
 * @params
 * @table
 * @row{flagp, fexcept_t *, [out] Where the states of the flags go.}
 * @row{excepts, int, [in] The exceptions, ORed together; its bits outside
 *   @p{FE_ALL_EXCEPT} are ignored.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mxcsr, uint32_t, MXCSR}
 * @row{status, uint16_t, The x87 status word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}: @p{fegetexceptflag()}
 *   shall store at @p flagp the states of the floating-point exception flags
 *   that @p excepts names (the bit of each of them whose flag is set), leave
 *   the environment as it is, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_002}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}: @p{fegetexceptflag()}
 *   shall read MXCSR into @p mxcsr with @p{__stmxcsr()} and the x87 status word
 *   into @p status with @p{__fnstsw()}, store at @p flagp the bits of
 *   @p excepts within @p{FE_ALL_EXCEPT} that are set in either, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 * 2. Use the macro @p{__stmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 * 3. Use the macro @p{__fnstsw()} with the argument the address of @p{status}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 * 4. Set @p{*flagp} to @p{(mxcsr | status) & excepts}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 * 5. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FEGETEXCEPTFLAG_01}
 *
 * @calls
 * None.
 */
int
fegetexceptflag(fexcept_t *flagp, int excepts)
{
	uint32_t mxcsr;
	uint16_t status;

	excepts &= FE_ALL_EXCEPT;
	__stmxcsr(&mxcsr);
	__fnstsw(&status);
	*flagp = (mxcsr | status) & excepts;
	return (0);
}

/**
 * @funcname fesetexceptflag
 *
 * @description
 * Sets the floating-point exception flags that @p excepts names to their states
 * at @p flagp, without raising the exceptions.
 *
 * @params
 * @table
 * @row{flagp, const fexcept_t *, [in] The states of the flags, as
 *   fegetexceptflag() stored them.}
 * @row{excepts, int, [in] The exceptions, ORed together; its bits outside
 *   @p{FE_ALL_EXCEPT} are ignored.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{env, fenv_t, The environment of the x87 unit and MXCSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}: @p{fesetexceptflag()}
 *   shall set the floating-point exception flags that @p excepts names to their
 *   states at @p flagp, without raising the exceptions, leave the other flags
 *   and the rest of the environment as they are, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_003}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}: @p{fesetexceptflag()}
 *   shall store the environment of the x87 unit in @p{env.__x87} with
 *   @p{__fnstenv()}, replace the bits of @p excepts within @p{FE_ALL_EXCEPT} in
 *   its status word with those of @p{*flagp}, load it back with @p{__fldenv()},
 *   replace the same bits of MXCSR, read into @p{env.__mxcsr} with
 *   @p{__stmxcsr()}, with those of @p{*flagp}, write it back with
 *   @p{__ldmxcsr()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 2. Use the macro @p{__fnstenv()} with the argument the address of
 *    @p{env.__x87}. @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 3. Keep only the bits @p{~excepts} of @p{env.__x87.__status}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 4. Set the bits @p{*flagp & excepts} in @p{env.__x87.__status}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 5. Use the macro @p{__fldenv()} with the argument the address of
 *    @p{env.__x87}. @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 6. Use the macro @p{__stmxcsr()} with the argument the address of
 *    @p{env.__mxcsr}. @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 7. Keep only the bits @p{~excepts} of @p{env.__mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 8. Set the bits @p{*flagp & excepts} in @p{env.__mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 9. Use the macro @p{__ldmxcsr()} with the argument the address of
 *    @p{env.__mxcsr}. @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 * 10. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FESETEXCEPTFLAG_01}
 *
 * @calls
 * None.
 */
int
fesetexceptflag(const fexcept_t *flagp, int excepts)
{
	fenv_t env;

	excepts &= FE_ALL_EXCEPT;
	__fnstenv(&env.__x87);
	env.__x87.__status &= ~excepts;
	env.__x87.__status |= *flagp & excepts;
	__fldenv(&env.__x87);
	__stmxcsr(&env.__mxcsr);
	env.__mxcsr &= ~excepts;
	env.__mxcsr |= *flagp & excepts;
	__ldmxcsr(&env.__mxcsr);
	return (0);
}

/**
 * @funcname feraiseexcept
 *
 * @description
 * Raises the floating-point exceptions that @p excepts names.
 *
 * @params
 * @table
 * @row{excepts, int, [in] The exceptions, ORed together; its bits outside
 *   @p{FE_ALL_EXCEPT} are ignored.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ex, fexcept_t, The flags to set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}: @p{feraiseexcept()} shall
 *   raise the floating-point exceptions that its argument names, which sets
 *   their flags (the exceptions being masked), leave the other flags and the
 *   rest of the environment as they are, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_004}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}: @p{feraiseexcept()} shall
 *   call @p{fesetexceptflag()} once with the address of @p ex, set to the bits
 *   of @p excepts within @p{FE_ALL_EXCEPT}, and these bits, then wait for the
 *   x87 unit once with @p{__fwait()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 * 2. Set @p ex to @p excepts. @llrref{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 * 3. Call @p fesetexceptflag() with the arguments the address of @p ex and
 *    @p excepts. @llrref{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 * 4. Use the macro @p{__fwait()}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 * 5. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FERAISEEXCEPT_01}
 *
 * @calls
 * - fesetexceptflag()
 */
int
feraiseexcept(int excepts)
{
	fexcept_t ex;

	excepts &= FE_ALL_EXCEPT;
	ex = excepts;
	(void) fesetexceptflag(&ex, excepts);
	__fwait();
	return (0);
}

/**
 * @funcname fetestexcept
 *
 * @description
 * Tells which of the floating-point exception flags that @p excepts names are
 * set.
 *
 * @params
 * @table
 * @row{excepts, int, [in] The exceptions, ORed together; its bits outside
 *   @p{FE_ALL_EXCEPT} are ignored.}
 * @endtable
 *
 * @return The bits of @p excepts (within @p{FE_ALL_EXCEPT}) whose exception
 * flags are set, 0 if none is.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mxcsr, uint32_t, MXCSR}
 * @row{status, uint16_t, The x87 status word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}: @p{fetestexcept()} shall
 *   return the bits of its argument that name floating-point exceptions whose
 *   flags are set, 0 if there is none, and leave the environment as it is.
 *   @traced_from{SRQ_LIBM_FENV_005}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}: @p{fetestexcept()} shall
 *   read MXCSR into @p mxcsr with @p{__stmxcsr()} and the x87 status word into
 *   @p status with @p{__fnstsw()}, and return the bits of @p excepts within
 *   @p{FE_ALL_EXCEPT} that are set in either.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}
 * 2. Use the macro @p{__stmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}
 * 3. Use the macro @p{__fnstsw()} with the argument the address of @p{status}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}
 * 4. Return @p{(status | mxcsr) & excepts}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FETESTEXCEPT_01}
 *
 * @calls
 * None.
 */
int
fetestexcept(int excepts)
{
	uint32_t mxcsr;
	uint16_t status;

	excepts &= FE_ALL_EXCEPT;
	__stmxcsr(&mxcsr);
	__fnstsw(&status);
	return ((status | mxcsr) & excepts);
}

/**
 * @funcname fegetround
 *
 * @description
 * Returns the current rounding direction.
 *
 * @return The rounding direction: @p{FE_TONEAREST}, @p{FE_DOWNWARD},
 * @p{FE_UPWARD} or @p{FE_TOWARDZERO}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{control, uint16_t, The x87 control word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FEGETROUND_01}: @p{fegetround()} shall return
 *   the current rounding direction of the calling process: @p{FE_TONEAREST},
 *   @p{FE_DOWNWARD}, @p{FE_UPWARD} or @p{FE_TOWARDZERO}.
 *   @traced_from{SRQ_LIBM_FENV_006}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FEGETROUND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FEGETROUND_01}: @p{fegetround()} shall read
 *   the x87 control word into @p control with @p{__fnstcw()} and return its
 *   bits @p{_ROUND_MASK}.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FEGETROUND_01}
 *
 * @design
 * 1. Use the macro @p{__fnstcw()} with the argument the address of @p{control}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEGETROUND_01}
 * 2. Return @p{control & _ROUND_MASK}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEGETROUND_01}
 *
 * @calls
 * None.
 */
int
fegetround(void)
{
	uint16_t control;

	__fnstcw(&control);
	return (control & _ROUND_MASK);
}

/**
 * @funcname fesetround
 *
 * @description
 * Sets the current rounding direction to @p rounding.
 *
 * @params
 * @table
 * @row{rounding, int, [in] The rounding direction.}
 * @endtable
 *
 * @return 0, or -1 if @p rounding is not a rounding direction.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mxcsr, uint32_t, MXCSR}
 * @row{control, uint16_t, The x87 control word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FESETROUND_01}: If its argument is
 *   @p{FE_TONEAREST}, @p{FE_DOWNWARD}, @p{FE_UPWARD} or @p{FE_TOWARDZERO},
 *   @p{fesetround()} shall make it the rounding direction of the operations of
 *   the calling process in float, double and long double, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_007}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FESETROUND_02}: If its argument is none of
 *   these, @p{fesetround()} shall leave the rounding direction as it is and
 *   return -1.
 *   @traced_from{SRQ_LIBM_FENV_007}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FESETROUND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FESETROUND_01}: If @p rounding has a bit
 *   outside @p{_ROUND_MASK}, @p{fesetround()} shall return -1 and change no
 *   register.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}: If @p rounding has no bit
 *   outside @p{_ROUND_MASK}, @p{fesetround()} shall set the rounding control
 *   field (@p{_ROUND_MASK}) of the x87 control word, read with @p{__fnstcw()},
 *   to @p rounding and load it with @p{__fldcw()}, set the rounding control
 *   field of MXCSR (@p{_ROUND_MASK} shifted by @p{_SSE_ROUND_SHIFT}), read with
 *   @p{__stmxcsr()}, to @p rounding shifted by @p{_SSE_ROUND_SHIFT} and write
 *   it with @p{__ldmxcsr()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FESETROUND_01}
 *
 * @design
 * 1. If @p{rounding & ~_ROUND_MASK} is not equal to 0:
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_01}
 *    1. Return -1.
 * 2. Use the macro @p{__fnstcw()} with the argument the address of @p{control}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 3. Keep only the bits @p{~_ROUND_MASK} of @p control.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 4. Set the bits @p rounding in @p control.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 5. Use the macro @p{__fldcw()} with the argument the address of @p{control}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 6. Use the macro @p{__stmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 7. Keep only the bits @p{~(_ROUND_MASK << _SSE_ROUND_SHIFT)} of @p mxcsr.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 8. Set the bits @p{rounding << _SSE_ROUND_SHIFT} in @p mxcsr.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 9. Use the macro @p{__ldmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 * 10. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FESETROUND_02}
 *
 * @calls
 * None.
 */
int
fesetround(int rounding)
{
	uint32_t mxcsr;
	uint16_t control;

	if (rounding & ~_ROUND_MASK) {
		return (-1);
	}
	__fnstcw(&control);
	control &= ~_ROUND_MASK;
	control |= rounding;
	__fldcw(&control);
	__stmxcsr(&mxcsr);
	mxcsr &= ~(_ROUND_MASK << _SSE_ROUND_SHIFT);
	mxcsr |= rounding << _SSE_ROUND_SHIFT;
	__ldmxcsr(&mxcsr);
	return (0);
}

/**
 * @funcname fegetenv
 *
 * @description
 * Stores the current floating-point environment at @p envp.
 *
 * @params
 * @table
 * @row{envp, fenv_t *, [out] Where the environment goes.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FEGETENV_01}: @p{fegetenv()} shall store at
 *   @p envp the current floating-point environment (the rounding direction, the
 *   exception flags and the masks of the exceptions), leave the environment as
 *   it is, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_008}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FEGETENV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FEGETENV_01}: @p{fegetenv()} shall store the
 *   environment of the x87 unit at @p{envp->__x87} with @p{__fnstenv()} and
 *   MXCSR at @p{envp->__mxcsr} with @p{__stmxcsr()}, load the x87 control word
 *   back from @p{envp->__x87.__control} with @p{__fldcw()} (@p{__fnstenv()}
 *   masks the x87 exceptions), and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FEGETENV_01}
 *
 * @design
 * 1. Use the macro @p{__fnstenv()} with the argument the address of
 *    @p{envp->__x87}. @llrref{LLRQ_LIBM_FENV_X86_64_FEGETENV_01}
 * 2. Use the macro @p{__stmxcsr()} with the argument the address of
 *    @p{envp->__mxcsr}. @llrref{LLRQ_LIBM_FENV_X86_64_FEGETENV_01}
 * 3. Use the macro @p{__fldcw()} with the argument the address of
 *    @p{envp->__x87.__control}. @llrref{LLRQ_LIBM_FENV_X86_64_FEGETENV_01}
 * 4. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FEGETENV_01}
 *
 * @calls
 * None.
 */
int
fegetenv(fenv_t *envp)
{
	__fnstenv(&envp->__x87);
	__stmxcsr(&envp->__mxcsr);
	/*
	 * fnstenv masks all exceptions, so we need to restore the
	 * control word to avoid this side effect.
	 */
	__fldcw(&envp->__x87.__control);
	return (0);
}

/**
 * @funcname feholdexcept
 *
 * @description
 * Stores the current floating-point environment at @p envp, clears the
 * exception flags and masks every exception (non-stop mode).
 *
 * @params
 * @table
 * @row{envp, fenv_t *, [out] Where the environment goes.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mxcsr, uint32_t, MXCSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}: @p{feholdexcept()} shall
 *   store the current floating-point environment at @p envp, clear every
 *   exception flag, mask every exception, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_010}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}: @p{feholdexcept()} shall
 *   read MXCSR into @p mxcsr with @p{__stmxcsr()}, store the environment of the
 *   x87 unit at @p{envp->__x87} with @p{__fnstenv()} (which masks the x87
 *   exceptions), clear the x87 exception flags with @p{__fnclex()}, store
 *   @p mxcsr at @p{envp->__mxcsr}, write MXCSR with @p{__ldmxcsr()} with its
 *   bits @p{FE_ALL_EXCEPT} clear and its bits @p{FE_ALL_EXCEPT <<
 *   _SSE_EMASK_SHIFT} set, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 *
 * @design
 * 1. Use the macro @p{__stmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 2. Use the macro @p{__fnstenv()} with the argument the address of
 *    @p{envp->__x87}. @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 3. Use the macro @p{__fnclex()}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 4. Set @p{envp->__mxcsr} to @p mxcsr.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 5. Keep only the bits @p{~FE_ALL_EXCEPT} of @p mxcsr.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 6. Set the bits @p{FE_ALL_EXCEPT << _SSE_EMASK_SHIFT} in @p mxcsr.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 7. Use the macro @p{__ldmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 * 8. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FEHOLDEXCEPT_01}
 *
 * @calls
 * None.
 */
int
feholdexcept(fenv_t *envp)
{
	uint32_t mxcsr;

	__stmxcsr(&mxcsr);
	__fnstenv(&envp->__x87);
	__fnclex();
	envp->__mxcsr = mxcsr;
	mxcsr &= ~FE_ALL_EXCEPT;
	mxcsr |= FE_ALL_EXCEPT << _SSE_EMASK_SHIFT;
	__ldmxcsr(&mxcsr);
	return (0);
}

/**
 * @funcname fesetenv
 *
 * @description
 * Makes the floating-point environment at @p envp the current one, without
 * raising exceptions.
 *
 * @params
 * @table
 * @row{envp, const fenv_t *, [in] The environment, as fegetenv() or
 *   feholdexcept() stored it, or @p{FE_DFL_ENV}.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FESETENV_01}: @p{fesetenv()} shall make the
 *   floating-point environment at @p envp, as @p{fegetenv()} or
 *   @p{feholdexcept()} stored it, the current one, without raising exceptions,
 *   and return 0.
 *   @traced_from{SRQ_LIBM_FENV_009}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FESETENV_01}
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FESETENV_02}: If @p envp is @p{FE_DFL_ENV},
 *   @p{fesetenv()} shall set the rounding direction to the nearest, clear every
 *   exception flag and mask every exception, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_012}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FESETENV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FESETENV_01}: @p{fesetenv()} shall load the
 *   environment of the x87 unit from @p{envp->__x87} with @p{__fldenvx()} and
 *   MXCSR from @p{envp->__mxcsr} with @p{__ldmxcsr()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FESETENV_01,
 *     HLRQ_LIBM_FENV_X86_64_FESETENV_02}
 *
 * @design
 * 1. Use the macro @p{__fldenvx()} with the argument @p{envp->__x87}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FESETENV_01}
 * 2. Use the macro @p{__ldmxcsr()} with the argument the address of
 *    @p{envp->__mxcsr}. @llrref{LLRQ_LIBM_FENV_X86_64_FESETENV_01}
 * 3. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FESETENV_01}
 *
 * @calls
 * None.
 */
int
fesetenv(const fenv_t *envp)
{
	/*
	 * Using fldenvx() instead of fldenv() tells the compiler that this
	 * instruction clobbers the i387 register stack, because we restore
	 * the tag word from the saved environment.
	 */
	__fldenvx(envp->__x87);
	__ldmxcsr(&envp->__mxcsr);
	return (0);
}

/**
 * @funcname feupdateenv
 *
 * @description
 * Makes the floating-point environment at @p envp the current one, then raises
 * the exceptions whose flags were set.
 *
 * @params
 * @table
 * @row{envp, const fenv_t *, [in] The environment, as fegetenv() or
 *   feholdexcept() stored it, or @p{FE_DFL_ENV}.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mxcsr, uint32_t, MXCSR}
 * @row{status, uint16_t, The x87 status word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}: @p{feupdateenv()} shall make
 *   the floating-point environment at @p envp the current one, then raise the
 *   exceptions whose flags were set before, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_011}
 *   @traces_to{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}: @p{feupdateenv()} shall read
 *   the x87 status word into @p status with @p{__fnstsw()} and MXCSR into
 *   @p mxcsr with @p{__stmxcsr()}, call @p{fesetenv()} once with @p envp, then
 *   call @p{feraiseexcept()} once with the bits @p{FE_ALL_EXCEPT} of @p{mxcsr |
 *   status}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 *
 * @design
 * 1. Use the macro @p{__fnstsw()} with the argument the address of @p{status}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 * 2. Use the macro @p{__stmxcsr()} with the argument the address of @p{mxcsr}.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 * 3. Call @p fesetenv() with the argument @p envp.
 *    @llrref{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 * 4. Call @p feraiseexcept() with the argument @p{(mxcsr | status) &
 *    FE_ALL_EXCEPT}. @llrref{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 * 5. Return 0. @llrref{LLRQ_LIBM_FENV_X86_64_FEUPDATEENV_01}
 *
 * @calls
 * - fesetenv()
 * - feraiseexcept()
 */
int
feupdateenv(const fenv_t *envp)
{
	uint32_t mxcsr;
	uint16_t status;

	__fnstsw(&status);
	__stmxcsr(&mxcsr);
	(void) fesetenv(envp);
	(void) feraiseexcept((mxcsr | status) & FE_ALL_EXCEPT);
	return (0);
}
