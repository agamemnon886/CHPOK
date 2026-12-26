/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: adapted from
 * kernel/arch/x86/thread.c for arm64.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void; deviations are documented where a guideline
 * can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_context is used as the
 * typedef jet_context_t (declared in asp/cswitch.h); the declaration of
 * ja_kernel_thread() is moved to thread.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/thread.c (the CPU support packages are in kernel/csps);
 * sysreg.h is include/csps/arm64/cpu/sysreg.h, shared with the hypervisor.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * Kernel thread contexts on arm64.
 */

#include <asp/arch.h>

#include <libc.h>
#include <asp/cswitch.h>

#include "thread.h"
#include <cpu/sysreg.h>

/*
 * MISRA C:2025 Dir 1.2 deviation (this file): read_sysreg() is a GNU
 * statement expression, see sysreg.h.
 */


/**
 * @funcname ja_context_init
 *
 * @description
 * Creates the context of a new kernel thread at the top of its stack: it starts
 * in ja_kernel_thread(), which calls the entry, with the current interrupt mask
 * (the same guess as on x86).
 *
 * @params
 * @table
 * @row{sp, jet_stack_t, [in] The stack.}
 * @row{entry, void (*)(void), [in] The thread's entry.}
 * @endtable
 *
 * @return The context.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ctx, jet_context_t *, The context}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}: @p ja_context_init() shall
 *   create the context of a new kernel thread at the top of its stack, so that
 *   switching to it calls the entry, with the interrupt mask that the processor
 *   has now.
 *   @traced_from{SRQ_JET_THR_013}
 *   @traces_to{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}: @p ja_context_init() shall
 *   set every byte of a context (@p jet_context_t) that ends at @p sp to 0 with
 *   @p memset(), set its @p daif to the value of DAIF (@p read_sysreg()), its
 *   @p fp to 0, its @p{x19_x28[0]} to @p entry and its @p lr to the address of
 *   @p ja_kernel_thread, and return its address (@p sp minus its size).
 *   @traced_from{HLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 *
 * @design
 * 1. Set @p ctx to @p{(jet_context_t*)(sp - sizeof(*ctx))}.
 *    @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 * 2. Call @p memset() with the arguments @p ctx, @p 0 and @p{sizeof (*ctx)}.
 *    @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 * 3. Set @p{ctx->daif} to @p{read_sysreg(daif)}.
 *    @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 * 4. Set @p{ctx->fp} to @p 0. @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 * 5. Set @p{ctx->x19_x28[0]} to @p{(uint64_t)entry}.
 *    @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 * 6. Set @p{ctx->lr} to @p{(uint64_t)ja_kernel_thread}.
 *    @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 * 7. Return @p ctx. @llrref{LLRQ_THREAD_ARM64_JA_CONTEXT_INIT_01}
 *
 * @calls
 * - memset()
 */
/*
 * MISRA C:2025 Rule 11.1 and Rule 11.4 deviation: the initial context is
 * built on the new thread's stack, which is given as an address, and the
 * entry point is stored as an integer in the register slot that the
 * context switch code jumps to.
 */
jet_context_t* ja_context_init (jet_stack_t sp, void (*entry)(void))
{
    jet_context_t* ctx = (jet_context_t*)(sp - sizeof(*ctx));

    (void) memset (ctx, 0, sizeof (*ctx));
    /*
     * Same guess as on x86: interrupt mask for the switched context is
     * the same as the current one.
     */
    ctx->daif = read_sysreg(daif);
    // Registers below are filled in accordance to ja_kernel_thread().
    ctx->fp = 0;
    ctx->x19_x28[0] = (uint64_t)entry;
    ctx->lr = (uint64_t)ja_kernel_thread;

    return ctx;
}
