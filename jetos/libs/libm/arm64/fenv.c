/*-
 * Copyright (c) 2004 David Schultz <das@FreeBSD.ORG>
 * Copyright (c) 2013 Andrew Turner <andrew@FreeBSD.ORG>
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
 * lib/msun/aarch64/fenv.c (main, 2813ca7d2514) to libpok's mathematical library
 * (libpok/libm/arm64/fenv.c), for <fenv.h>: the inline functions of
 * lib/msun/aarch64/fenv.h (__feclearexcept_int() and the others) are the bodies
 * of the functions that called them; every function that takes exceptions keeps
 * only their bits of FE_ALL_EXCEPT; feholdexcept() clears the exception flags
 * in FPSR (FreeBSD cleared there the bits of the trap enables, which FPSR
 * doesn't have, and left the flags set); fegetenv() and fesetenv() place FPCR
 * with _FENV_FPCR_SHIFT; the parameter of fesetround() is rounding, which is no
 * other external name; fegetmode(), fesetmode(), __fe_dfl_mode,
 * feenableexcept(), fedisableexcept() and fegetexcept(), which POSIX doesn't
 * have, are left out; the file and the functions have Doxygen headers, with
 * their requirements.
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
 * The functions of <fenv.h> for arm64, which read and write FPCR and FPSR:
 * libm, from FreeBSD.
 */

#include <stdint.h>
#include <fenv.h>

#include "fpmath.h"

/*
 * The default floating-point environment, FE_DFL_ENV: FPCR 0 (rounding to
 * the nearest, no trap enabled) and FPSR 0 (no flag set).
 */
const fenv_t __fe_dfl_env = 0;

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
 * @row{r, fexcept_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}: @p{feclearexcept()} shall
 *   clear the floating-point exception flags that its argument names (its bits
 *   of @p{FE_INVALID}, @p{FE_DIVBYZERO}, @p{FE_OVERFLOW}, @p{FE_UNDERFLOW} and
 *   @p{FE_INEXACT}), leave the other flags and the rest of the environment as
 *   they are, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_001}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}: @p{feclearexcept()} shall
 *   read FPSR into @p r with @p{__mrs_fpsr()}, clear in it the bits of
 *   @p excepts within @p{FE_ALL_EXCEPT}, write it back with @p{__msr_fpsr()},
 *   and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 * 2. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 * 3. Keep only the bits @p{~excepts} of @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 * 4. Use the macro @p{__msr_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 * 5. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FECLEAREXCEPT_01}
 *
 * @calls
 * None.
 */
int
feclearexcept(int excepts)
{
	fexcept_t r;

	excepts &= FE_ALL_EXCEPT;
	__mrs_fpsr(r);
	r &= ~excepts;
	__msr_fpsr(r);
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
 * @row{r, fexcept_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}: @p{fegetexceptflag()}
 *   shall store at @p flagp the states of the floating-point exception flags
 *   that @p excepts names (the bit of each of them whose flag is set), leave
 *   the environment as it is, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_002}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}: @p{fegetexceptflag()}
 *   shall read FPSR into @p r with @p{__mrs_fpsr()}, store at @p flagp the bits
 *   of @p excepts within @p{FE_ALL_EXCEPT} that are set in it, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}
 * 2. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}
 * 3. Set @p{*flagp} to @p{r & excepts}.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}
 * 4. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FEGETEXCEPTFLAG_01}
 *
 * @calls
 * None.
 */
int
fegetexceptflag(fexcept_t *flagp, int excepts)
{
	fexcept_t r;

	excepts &= FE_ALL_EXCEPT;
	__mrs_fpsr(r);
	*flagp = r & excepts;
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
 * @row{r, fexcept_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}: @p{fesetexceptflag()}
 *   shall set the floating-point exception flags that @p excepts names to their
 *   states at @p flagp, without raising the exceptions, leave the other flags
 *   and the rest of the environment as they are, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_003}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}: @p{fesetexceptflag()}
 *   shall read FPSR into @p r with @p{__mrs_fpsr()}, replace in it the bits of
 *   @p excepts within @p{FE_ALL_EXCEPT} with those of @p{*flagp}, write it back
 *   with @p{__msr_fpsr()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 * 2. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 * 3. Keep only the bits @p{~excepts} of @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 * 4. Set the bits @p{*flagp & excepts} in @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 * 5. Use the macro @p{__msr_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 * 6. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FESETEXCEPTFLAG_01}
 *
 * @calls
 * None.
 */
int
fesetexceptflag(const fexcept_t *flagp, int excepts)
{
	fexcept_t r;

	excepts &= FE_ALL_EXCEPT;
	__mrs_fpsr(r);
	r &= ~excepts;
	r |= *flagp & excepts;
	__msr_fpsr(r);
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
 * @row{r, fexcept_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}: @p{feraiseexcept()} shall
 *   raise the floating-point exceptions that its argument names, which sets
 *   their flags (the exceptions being masked), leave the other flags and the
 *   rest of the environment as they are, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_004}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}: @p{feraiseexcept()} shall
 *   read FPSR into @p r with @p{__mrs_fpsr()}, set in it the bits of @p excepts
 *   within @p{FE_ALL_EXCEPT}, write it back with @p{__msr_fpsr()}, and return
 *   0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 * 2. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 * 3. Set the bits @p excepts in @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 * 4. Use the macro @p{__msr_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 * 5. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FERAISEEXCEPT_01}
 *
 * @calls
 * None.
 */
int
feraiseexcept(int excepts)
{
	fexcept_t r;

	excepts &= FE_ALL_EXCEPT;
	__mrs_fpsr(r);
	r |= excepts;
	__msr_fpsr(r);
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
 * @row{r, fexcept_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}: @p{fetestexcept()} shall
 *   return the bits of its argument that name floating-point exceptions whose
 *   flags are set, 0 if there is none, and leave the environment as it is.
 *   @traced_from{SRQ_LIBM_FENV_005}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}: @p{fetestexcept()} shall read
 *   FPSR into @p r with @p{__mrs_fpsr()} and return the bits of @p excepts
 *   within @p{FE_ALL_EXCEPT} that are set in it.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}
 *
 * @design
 * 1. Keep only the bits @p{FE_ALL_EXCEPT} of @p excepts.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}
 * 2. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}
 * 3. Return @p{r & excepts}. @llrref{LLRQ_LIBM_FENV_ARM64_FETESTEXCEPT_01}
 *
 * @calls
 * None.
 */
int
fetestexcept(int excepts)
{
	fexcept_t r;

	excepts &= FE_ALL_EXCEPT;
	__mrs_fpsr(r);
	return (r & excepts);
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
 * @row{r, fenv_t, FPCR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FEGETROUND_01}: @p{fegetround()} shall return
 *   the current rounding direction of the calling process: @p{FE_TONEAREST},
 *   @p{FE_DOWNWARD}, @p{FE_UPWARD} or @p{FE_TOWARDZERO}.
 *   @traced_from{SRQ_LIBM_FENV_006}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FEGETROUND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FEGETROUND_01}: @p{fegetround()} shall read
 *   FPCR into @p r with @p{__mrs_fpcr()} and return its field RMode, @p{(r >>
 *   _ROUND_SHIFT) & _ROUND_MASK}.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FEGETROUND_01}
 *
 * @design
 * 1. Use the macro @p{__mrs_fpcr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETROUND_01}
 * 2. Return @p{(r >> _ROUND_SHIFT) & _ROUND_MASK}.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETROUND_01}
 *
 * @calls
 * None.
 */
int
fegetround(void)
{
	fenv_t r;

	__mrs_fpcr(r);
	return ((r >> _ROUND_SHIFT) & _ROUND_MASK);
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
 * @row{r, fenv_t, FPCR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FESETROUND_01}: If its argument is
 *   @p{FE_TONEAREST}, @p{FE_DOWNWARD}, @p{FE_UPWARD} or @p{FE_TOWARDZERO},
 *   @p{fesetround()} shall make it the rounding direction of the operations of
 *   the calling process in float, double and long double, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_007}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FESETROUND_02}: If its argument is none of
 *   these, @p{fesetround()} shall leave the rounding direction as it is and
 *   return -1.
 *   @traced_from{SRQ_LIBM_FENV_007}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FESETROUND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FESETROUND_01}: If @p rounding has a bit
 *   outside @p{_ROUND_MASK}, @p{fesetround()} shall return -1 and change no
 *   register.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}: If @p rounding has no bit
 *   outside @p{_ROUND_MASK}, @p{fesetround()} shall read FPCR into @p r with
 *   @p{__mrs_fpcr()}, set its field RMode (@p{_ROUND_MASK} shifted by
 *   @p{_ROUND_SHIFT}) to @p rounding, write it back with @p{__msr_fpcr()}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FESETROUND_01}
 *
 * @design
 * 1. If @p{rounding & ~_ROUND_MASK} is not equal to 0:
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETROUND_01}
 *    1. Return -1.
 * 2. Use the macro @p{__mrs_fpcr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 * 3. Keep only the bits @p{~(_ROUND_MASK << _ROUND_SHIFT)} of @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 * 4. Set the bits @p{rounding << _ROUND_SHIFT} in @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 * 5. Use the macro @p{__msr_fpcr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 * 6. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FESETROUND_02}
 *
 * @calls
 * None.
 */
int
fesetround(int rounding)
{
	fenv_t r;

	if (rounding & ~_ROUND_MASK) {
		return (-1);
	}
	__mrs_fpcr(r);
	r &= ~(_ROUND_MASK << _ROUND_SHIFT);
	r |= rounding << _ROUND_SHIFT;
	__msr_fpcr(r);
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
 * @table
 * @row{fpcr, uint64_t, FPCR}
 * @row{fpsr, uint64_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FEGETENV_01}: @p{fegetenv()} shall store at
 *   @p envp the current floating-point environment (the rounding direction, the
 *   exception flags and the masks of the exceptions), leave the environment as
 *   it is, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_008}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FEGETENV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FEGETENV_01}: @p{fegetenv()} shall read FPCR
 *   into @p fpcr with @p{__mrs_fpcr()} and read FPSR into @p fpsr with
 *   @p{__mrs_fpsr()}, store @p{fpsr | (fpcr << _FENV_FPCR_SHIFT)} at @p envp,
 *   and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FEGETENV_01}
 *
 * @design
 * 1. Use the macro @p{__mrs_fpcr()} with the argument @p fpcr.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETENV_01}
 * 2. Use the macro @p{__mrs_fpsr()} with the argument @p fpsr.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETENV_01}
 * 3. Set @p{*envp} to @p{fpsr | (fpcr << _FENV_FPCR_SHIFT)}.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEGETENV_01}
 * 4. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FEGETENV_01}
 *
 * @calls
 * None.
 */
int
fegetenv(fenv_t *envp)
{
	uint64_t fpcr;
	uint64_t fpsr;

	__mrs_fpcr(fpcr);
	__mrs_fpsr(fpsr);
	*envp = fpsr | (fpcr << _FENV_FPCR_SHIFT);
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
 * @row{r, fenv_t, FPCR, then FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}: @p{feholdexcept()} shall
 *   store the current floating-point environment at @p envp, clear every
 *   exception flag, mask every exception, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_010}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}: @p{feholdexcept()} shall read
 *   FPCR into @p r with @p{__mrs_fpcr()}, store @p{r << _FENV_FPCR_SHIFT} at
 *   @p envp, clear the bits @p{_ENABLE_MASK} in @p r and write it back with
 *   @p{__msr_fpcr()}, then read FPSR into @p r with @p{__mrs_fpsr()}, add its
 *   lower 32 bits to @p{*envp}, clear the bits @p{FE_ALL_EXCEPT} in it, write
 *   it back with @p{__msr_fpsr()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 *
 * @design
 * 1. Use the macro @p{__mrs_fpcr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 2. Set @p{*envp} to @p{r << _FENV_FPCR_SHIFT}.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 3. Keep only the bits @p{~(_ENABLE_MASK)} of @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 4. Use the macro @p{__msr_fpcr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 5. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 6. Set the bits @p{(uint32_t)r} in @p{*envp}.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 7. Keep only the bits @p{~FE_ALL_EXCEPT} of @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 8. Use the macro @p{__msr_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 * 9. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FEHOLDEXCEPT_01}
 *
 * @calls
 * None.
 */
int
feholdexcept(fenv_t *envp)
{
	fenv_t r;

	__mrs_fpcr(r);
	*envp = r << _FENV_FPCR_SHIFT;
	r &= ~(_ENABLE_MASK);
	__msr_fpcr(r);

	__mrs_fpsr(r);
	*envp |= (uint32_t)r;
	r &= ~FE_ALL_EXCEPT;
	__msr_fpsr(r);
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
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FESETENV_01}: @p{fesetenv()} shall make the
 *   floating-point environment at @p envp, as @p{fegetenv()} or
 *   @p{feholdexcept()} stored it, the current one, without raising exceptions,
 *   and return 0.
 *   @traced_from{SRQ_LIBM_FENV_009}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FESETENV_01}
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FESETENV_02}: If @p envp is @p{FE_DFL_ENV},
 *   @p{fesetenv()} shall set the rounding direction to the nearest, clear every
 *   exception flag and mask every exception, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_012}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FESETENV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FESETENV_01}: @p{fesetenv()} shall write the
 *   upper 32 bits of @p{*envp} to FPCR with @p{__msr_fpcr()} and its lower 32
 *   bits to FPSR with @p{__msr_fpsr()}, and return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FESETENV_01,
 *     HLRQ_LIBM_FENV_ARM64_FESETENV_02}
 *
 * @design
 * 1. Use the macro @p{__msr_fpcr()} with the argument @p{(*envp) >>
 *    _FENV_FPCR_SHIFT}. @llrref{LLRQ_LIBM_FENV_ARM64_FESETENV_01}
 * 2. Use the macro @p{__msr_fpsr()} with the argument
 *    @p{(fenv_t)(uint32_t)*envp}. @llrref{LLRQ_LIBM_FENV_ARM64_FESETENV_01}
 * 3. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FESETENV_01}
 *
 * @calls
 * None.
 */
int
fesetenv(const fenv_t *envp)
{
	__msr_fpcr((*envp) >> _FENV_FPCR_SHIFT);
	__msr_fpsr((fenv_t)(uint32_t)*envp);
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
 * @row{r, fexcept_t, FPSR}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}: @p{feupdateenv()} shall make
 *   the floating-point environment at @p envp the current one, then raise the
 *   exceptions whose flags were set before, and return 0.
 *   @traced_from{SRQ_LIBM_FENV_011}
 *   @traces_to{LLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}: @p{feupdateenv()} shall read
 *   FPSR into @p r with @p{__mrs_fpsr()}, call @p{fesetenv()} once with
 *   @p envp, then call @p{feraiseexcept()} once with @p{r & FE_ALL_EXCEPT}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}
 *
 * @design
 * 1. Use the macro @p{__mrs_fpsr()} with the argument @p r.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}
 * 2. Call @p fesetenv() with the argument @p envp.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}
 * 3. Call @p feraiseexcept() with the argument @p{r & FE_ALL_EXCEPT}.
 *    @llrref{LLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}
 * 4. Return 0. @llrref{LLRQ_LIBM_FENV_ARM64_FEUPDATEENV_01}
 *
 * @calls
 * - fesetenv()
 * - feraiseexcept()
 */
int
feupdateenv(const fenv_t *envp)
{
	fexcept_t r;

	__mrs_fpsr(r);
	(void) fesetenv(envp);
	(void) feraiseexcept(r & FE_ALL_EXCEPT);
	return (0);
}
