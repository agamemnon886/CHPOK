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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: essentially
 * Boolean conditions; U suffixes for unsigned constants; ja_inf_loop() is
 * declared _Noreturn; privileged instructions are documented as isolated
 * inline assembly; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: the GDB server is initialized
 * (debug exceptions are enabled in the kernel).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/arch.c (the CPU support packages are in kernel/csps);
 * sysreg.h is include/csps/arm64/cpu/sysreg.h, shared with the hypervisor.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm.
 */

/**
 * @file
 * The architecture's initialization and CPU control on arm64: the IRQ
 * mask, waiting for interrupts and resetting the CPU.
 */

#include <errno.h>
#include <asp/arch.h>
#include <asp/entries.h>
#include <bsp/bsp.h>

#include "space.h"
#include <cpu/sysreg.h>
#include "interrupt.h"

/**
 * @funcname pok_arch_init
 *
 * @description
 * Initializes the architecture at boot (from entry.S, with the MMU off): the
 * consoles (they work with the MMU off, so configuration errors can be
 * reported), the MMU (until then all memory is device memory), the board and
 * the GDB server's debug setup.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_ARM64_POK_ARCH_INIT_01}: @p pok_arch_init() shall
 *   initialize the processor and the board at boot: first the consoles, so that
 *   errors can be reported, then the memory spaces with the MMU, the board and
 *   the debug support.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_BOOT_003, SRQ_JET_MEM_002}
 *   @traces_to{LLRQ_ARCH_ARM64_POK_ARCH_INIT_01}
 * - @hlrid{HLRQ_ARCH_ARM64_POK_ARCH_INIT_02}: @p pok_arch_init() shall be the
 *   first C function of the kernel, which the entry code calls at exception
 *   level 1 with the MMU off, after it has dropped from level 2 if the kernel
 *   was entered there.
 *   @traced_from{SRQ_JET_BOOT_001}
 *   @traces_to{LLRQ_ARCH_ARM64_POK_ARCH_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_ARM64_POK_ARCH_INIT_01}: @p pok_arch_init() shall call, in
 *   this order, @p jet_console_init_all(), @p ja_space_init(), @p ja_bsp_init()
 *   and @p ja_gdb_init().
 *   @traced_from{HLRQ_ARCH_ARM64_POK_ARCH_INIT_01}
 * - @llrid{LLRQ_ARCH_ARM64_POK_ARCH_INIT_02}: @p pok_arch_init() shall be
 *   called once, by @p entry.S, before any other C function of the kernel.
 *   @traced_from{HLRQ_ARCH_ARM64_POK_ARCH_INIT_02}
 *
 * @design
 * 1. Call @p jet_console_init_all(). @llrref{LLRQ_ARCH_ARM64_POK_ARCH_INIT_01},
 *    @llrref{LLRQ_ARCH_ARM64_POK_ARCH_INIT_02}
 * 2. Call @p ja_space_init(). @llrref{LLRQ_ARCH_ARM64_POK_ARCH_INIT_01}
 * 3. Call @p ja_bsp_init(). @llrref{LLRQ_ARCH_ARM64_POK_ARCH_INIT_01}
 * 4. Call @p ja_gdb_init(). @llrref{LLRQ_ARCH_ARM64_POK_ARCH_INIT_01}
 *
 * @calls
 * - jet_console_init_all()
 * - ja_space_init()
 * - ja_bsp_init()
 * - ja_gdb_init()
 */
void pok_arch_init (void)
{
  // Console works with the MMU off, so configuration errors can be reported.
  jet_console_init_all();
  // MMU first: until it is enabled, all memory is treated as device memory.
  ja_space_init();
  ja_bsp_init();
#ifdef POK_NEEDS_GDB
  ja_gdb_init();
#endif /* POK_NEEDS_GDB */
}

/**
 * @funcname ja_preempt_disable
 *
 * @description
 * Masks IRQs (DAIF.I).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_ARM64_JA_PREEMPT_DISABLE_01}: @p ja_preempt_disable()
 *   shall mask the interrupts of the processor.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_ARCH_ARM64_JA_PREEMPT_DISABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_ARM64_JA_PREEMPT_DISABLE_01}: @p ja_preempt_disable()
 *   shall execute the instruction @p{msr daifset, #2} once, which sets the I
 *   bit of DAIF.
 *   @traced_from{HLRQ_ARCH_ARM64_JA_PREEMPT_DISABLE_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr daifset, #2}.
 *    @llrref{LLRQ_ARCH_ARM64_JA_PREEMPT_DISABLE_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (this file): privileged
 * instructions are written as GNU inline assembly, each isolated in a small
 * function.
 */
void ja_preempt_disable(void)
{
  __asm__ volatile ("msr daifset, #2" ::: "memory");
}

/**
 * @funcname ja_preempt_enable
 *
 * @description
 * Unmasks IRQs (DAIF.I).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_ARM64_JA_PREEMPT_ENABLE_01}: @p ja_preempt_enable() shall
 *   unmask the interrupts of the processor.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLE_01}: @p ja_preempt_enable() shall
 *   execute the instruction @p{msr daifclr, #2} once, which clears the I bit of
 *   DAIF.
 *   @traced_from{HLRQ_ARCH_ARM64_JA_PREEMPT_ENABLE_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr daifclr, #2}.
 *    @llrref{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLE_01}
 *
 * @calls
 * None.
 */
void ja_preempt_enable(void)
{
  __asm__ volatile ("msr daifclr, #2" ::: "memory");
}

/**
 * @funcname ja_preempt_enabled
 *
 * @description
 * Tells whether IRQs are unmasked.
 *
 * @return TRUE if they are.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_01}: If the interrupts of the
 *   processor are unmasked, @p ja_preempt_enabled() shall return true.
 *   @traced_from{SRQ_JET_INT_007}
 *   @traces_to{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_01}
 * - @hlrid{HLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_02}: If the interrupts of the
 *   processor are masked, @p ja_preempt_enabled() shall return false.
 *   @traced_from{SRQ_JET_INT_007}
 *   @traces_to{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_02}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_01}: If @p{DAIF_I} is not set in
 *   DAIF (@p read_sysreg()), @p ja_preempt_enabled() shall return true.
 *   @traced_from{HLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_01}
 * - @llrid{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_02}: If @p{DAIF_I} is set in DAIF
 *   (@p read_sysreg()), @p ja_preempt_enabled() shall return false.
 *   @traced_from{HLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_02}
 *
 * @design
 * 1. Return @p{((read_sysreg(daif) & DAIF_I) == 0U)}.
 *    @llrref{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_01},
 *    @llrref{LLRQ_ARCH_ARM64_JA_PREEMPT_ENABLED_02}
 *
 * @calls
 * None.
 */
pok_bool_t ja_preempt_enabled(void)
{
  return ((read_sysreg(daif) & DAIF_I) == 0U);
}

/**
 * @funcname ja_inf_loop
 *
 * @description
 * Waits for interrupts forever (wfi in a loop).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_ARM64_JA_INF_LOOP_01}: @p ja_inf_loop() shall halt the
 *   processor for ever.
 *   @traced_from{SRQ_JET_DBG_011, SRQ_JET_PART_007}
 *   @traces_to{LLRQ_ARCH_ARM64_JA_INF_LOOP_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_ARM64_JA_INF_LOOP_01}: @p ja_inf_loop() shall execute the
 *   instruction @p wfi again and again, without returning.
 *   @traced_from{HLRQ_ARCH_ARM64_JA_INF_LOOP_01}
 *
 * @design
 * 1. While @p true is true: @llrref{LLRQ_ARCH_ARM64_JA_INF_LOOP_01}
 *    1. Execute the assembly code @p wfi.
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 deviation: _Noreturn is a C11 keyword, accepted by GCC
 * in gnu99 mode; it tells the compiler and the reader that the function
 * doesn't return.
 */
_Noreturn void ja_inf_loop(void)
{
   while (true)
   {
      __asm__ volatile ("wfi");
   }
}

/**
 * @funcname ja_cpu_reset
 *
 * @description
 * Resets the CPU (through the board: PSCI).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_ARM64_JA_CPU_RESET_01}: @p ja_cpu_reset() shall reset the
 *   module through the board.
 *   @traced_from{SRQ_JET_BSP_001, SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_ARCH_ARM64_JA_CPU_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_ARM64_JA_CPU_RESET_01}: @p ja_cpu_reset() shall call
 *   @p ja_bsp_reset() once.
 *   @traced_from{HLRQ_ARCH_ARM64_JA_CPU_RESET_01}
 *
 * @design
 * 1. Call @p ja_bsp_reset(). @llrref{LLRQ_ARCH_ARM64_JA_CPU_RESET_01}
 *
 * @calls
 * - ja_bsp_reset()
 */
void ja_cpu_reset(void)
{
    ja_bsp_reset();
}
