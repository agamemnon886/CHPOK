/*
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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; essentially Boolean conditions; U
 * suffixes for unsigned constants; the macros use no reserved
 * identifiers; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: Doxygen comments for its macros.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented); the Doxygen headers of the static
 * inline functions are plain comments (they are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/sysreg.h (the CPU support packages are in kernel/csps);
 * moved from kernel/csps/arm64/sysreg.h, because the hypervisor uses it too;
 * write_sysreg() tells the compiler that the write may change memory.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the header is read by assembly
 * code too (the C part is left out there, __ASSEMBLER__); the immediates of
 * msr daifset and daifclr, values of SPSR, the boot core in MPIDR_EL1, the
 * exception level in CurrentEL and the bits of HCR_EL2, CNTHCTL_EL2 and
 * CPACR_EL1 that the start-up code sets are macros here, for the assembly
 * of the kernel and of the hypervisor.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm; read_sysreg() is marked with __extension__.
 */

#ifndef JET_ARM64_SYSREG_H
#define JET_ARM64_SYSREG_H

/**
 * @name The immediates of msr daifset and msr daifclr
 * The bits of the immediate of @p{msr daifset, #imm} (mask) and
 * @p{msr daifclr, #imm} (unmask): one for each kind of exception that
 * DAIF masks.
 * @{
 */

/**
 * @macroname DAIFSET_D
 *
 * @description
 * Debug exceptions (watchpoints, breakpoints, single steps): 8.
 */
#define DAIFSET_D 8

/**
 * @macroname DAIFSET_A
 *
 * @description
 * SErrors: 4.
 */
#define DAIFSET_A 4

/**
 * @macroname DAIFSET_I
 *
 * @description
 * IRQs: 2.
 */
#define DAIFSET_I 2

/**
 * @macroname DAIFSET_F
 *
 * @description
 * FIQs: 1.
 */
#define DAIFSET_F 1

/**
 * @macroname DAIFSET_ALL
 *
 * @description
 * Every kind of exception that DAIF masks.
 */
#define DAIFSET_ALL (DAIFSET_D | DAIFSET_A | DAIFSET_I | DAIFSET_F)

/** @} */

/**
 * @macroname SPSR_EL0T
 *
 * @description
 * The saved processor state with which eret enters user space: EL0 with
 * its own stack pointer (SP_EL0), in AArch64, with no exception masked
 * and no condition flag set, 0.
 */
#define SPSR_EL0T 0x0U

/**
 * @name SPSR of EL1 with every exception masked
 * The saved processor state with which eret enters EL1 from EL2, with
 * its own stack pointer (SP_EL1) and every exception masked.
 * @{
 */

/**
 * @macroname SPSR_M_EL1H
 *
 * @description
 * The mode field of SPSR for EL1 with SP_EL1 (EL1h): 5.
 */
#define SPSR_M_EL1H 5U

/**
 * @macroname SPSR_DAIF_ALL
 *
 * @description
 * The bits D, A, I and F of SPSR: every exception masked.
 */
#define SPSR_DAIF_ALL 0x3C0U

/**
 * @macroname SPSR_EL1H_ALL_MASKED
 *
 * @description
 * EL1h with every exception masked.
 */
#define SPSR_EL1H_ALL_MASKED (SPSR_DAIF_ALL | SPSR_M_EL1H)

/** @} */

/**
 * @macroname MPIDR_AFF0_MASK
 *
 * @description
 * The affinity level 0 of MPIDR_EL1, the number of the core in its
 * cluster: 0 for the boot core.
 */
#define MPIDR_AFF0_MASK 0xFFU

/**
 * @macroname CURRENTEL_EL_SHIFT
 *
 * @description
 * The place of the exception level in CurrentEL: bits 3 to 2.
 */
#define CURRENTEL_EL_SHIFT 2

/**
 * @macroname CURRENTEL_EL2
 *
 * @description
 * The value of CurrentEL at exception level 2.
 */
#define CURRENTEL_EL2 (2 << CURRENTEL_EL_SHIFT)

/**
 * @macroname HCR_EL2_RW
 *
 * @description
 * The bit of HCR_EL2 that makes EL1 run in AArch64.
 */
#define HCR_EL2_RW 0x80000000U

/**
 * @macroname CNTHCTL_EL2_EL1_TIMER
 *
 * @description
 * The bits EL1PCTEN and EL1PCEN of CNTHCTL_EL2: EL1 may read the physical
 * counter and use the physical timer.
 */
#define CNTHCTL_EL2_EL1_TIMER 3U

/**
 * @macroname CPACR_EL1_FPEN_ALL
 *
 * @description
 * The field FPEN of CPACR_EL1 set to 0b11: floating point and SIMD
 * instructions are not trapped at EL0 and EL1.
 */
#define CPACR_EL1_FPEN_ALL 0x300000U

#ifndef __ASSEMBLER__

#include <stdbool.h>
#include <stdint.h>

/**
 * @macroname read_sysreg
 *
 * @description
 * Reads a system register: its value (uint64_t).
 *
 * @params_macro
 * @row{reg, @d{The name of the register (e.g. daif).}}
 * @endtable
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (this header): system registers
 * are reached with GNU inline assembly, isolated in these macros and in
 * isb(); read_sysreg() is a GNU statement expression, marked with
 * __extension__, so that it yields the value read. Rule 20.10
 * (advisory): # makes the register name a part of the instruction.
 */
#define read_sysreg(reg) __extension__ ({                   \
    uint64_t sysreg_val;                                    \
    __asm__ volatile("mrs %0, " #reg : "=r" (sysreg_val));  \
    sysreg_val;                                             \
})

/**
 * @macroname write_sysreg
 *
 * @description
 * Writes a system register.
 *
 * @params_macro
 * @row{reg, @d{The name of the register.}}
 * @row{val, @d{The value written.}}
 * @endtable
 */
#define write_sysreg(reg, val) do {                         \
    uint64_t sysreg_val = (uint64_t)(val);                  \
    __asm__ volatile("msr " #reg ", %0" :                   \
                     : "r" (sysreg_val) : "memory");        \
} while(false)

/*
 * Instruction synchronization barrier (isb): later instructions see the effects
 * of system register writes before it.
 */
static inline void isb(void)
{
    __asm__ volatile("isb" ::: "memory");
}

/**
 * @macroname DAIF_I
 *
 * @description
 * DAIF.I: IRQs are masked.
 */
#define DAIF_I (1U << 7)

#endif /* !__ASSEMBLER__ */

#endif /* JET_ARM64_SYSREG_H */
