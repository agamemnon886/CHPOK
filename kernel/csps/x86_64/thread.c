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
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/thread.c to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void; the RFLAGS interrupt flag is an unsigned long
 * constant; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_context is used as the
 * typedef jet_context_t (declared in asp/cswitch.h); the declaration of
 * ja_kernel_thread() is moved to thread.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/thread.c (the CPU support packages are in kernel/csps).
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator; the
 * interrupt flag is RFLAGS_IF of <asp/gdb.h>.
 */

/**
 * @file
 * Kernel thread contexts on x86_64.
 */

#include <asp/arch.h>

#include <libc.h>
#include <asp/cswitch.h>
#include <asp/gdb.h>

#include "thread.h"


/**
 * @funcname ja_context_init
 *
 * @description
 * Creates the context of a new kernel thread at the top of its stack: it starts
 * in ja_kernel_thread(), which calls the entry, with the current interrupt
 * flag.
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
 * - @hlrid{HLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}: @p ja_context_init() shall
 *   create the context of a new kernel thread at the top of its stack, so that
 *   switching to it calls the entry, with the interrupt flag that the processor
 *   has now.
 *   @traced_from{SRQ_JET_THR_013}
 *   @traces_to{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01,
 *     LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_02,
 *     LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_03}
 *
 * @llr
 * - @llrid{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}: @p ja_context_init() shall
 *   set every byte of a context (@p jet_context_t) that ends at @p sp to 0 with
 *   @p memset(), set its @p rbp to 0, its @p rbx to @p entry and its @p ret to
 *   the address of @p ja_kernel_thread, and return its address (@p sp minus its
 *   size).
 *   @traced_from{HLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * - @llrid{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_02}: If @p ja_preempt_enabled()
 *   returns true, @p ja_context_init() shall set @p rflags of the context to
 *   @p{RFLAGS_IF}.
 *   @traced_from{HLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * - @llrid{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_03}: If @p ja_preempt_enabled()
 *   returns false, @p ja_context_init() shall set @p rflags of the context
 *   to 0.
 *   @traced_from{HLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 *
 * @design
 * 1. Set @p ctx to @p{(jet_context_t*)(sp - sizeof(*ctx))}.
 *    @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * 2. Call @p memset() with the arguments @p ctx, @p 0 and @p{sizeof (*ctx)}.
 *    @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * 3. If @p ja_preempt_enabled() is true:
 *    @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_02}
 *    1. Set @p{ctx->rflags} to @p{RFLAGS_IF}.
 * 4. Otherwise: @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_03}
 *    1. Set @p{ctx->rflags} to @p{0U}.
 * 5. Set @p{ctx->rbp} to @p 0. @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * 6. Set @p{ctx->rbx} to @p{(uint64_t)entry}.
 *    @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * 7. Set @p{ctx->ret} to @p{(uint64_t)ja_kernel_thread}.
 *    @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 * 8. Return @p ctx. @llrref{LLRQ_THREAD_X86_64_JA_CONTEXT_INIT_01}
 *
 * @calls
 * - memset()
 * - ja_preempt_enabled()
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
    * TODO: Current implementation of context switching requires
    * Interrupt Enabled flag to be specified when context for the switch
    * is created.
    *
    * Currently we use hardcoded guess, that flag for the switched context
    * should be same as current flag.
    *
    * In the future Interrupt Enabled flag should be same as one for
    * context we switched from.
    */
    if (ja_preempt_enabled()) {
        ctx->rflags = RFLAGS_IF;
    } else {
        ctx->rflags = 0U;
    }
    // Registers below are filled in accordance to ja_kernel_thread().
    ctx->rbp = 0;
    ctx->rbx = (uint64_t)entry;
    ctx->ret = (uint64_t)ja_kernel_thread;

    return ctx;
}
