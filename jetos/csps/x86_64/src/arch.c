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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/arch.c to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; ja_inf_loop() is declared _Noreturn; privileged
 * instructions are documented as isolated inline assembly; deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: #include
 * directives come before the code.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/arch.c (the CPU support packages are in kernel/csps); the
 * function headers follow outb() and inb(), which call x86_outb() and
 * x86_inb().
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
 * keyword asm; ja_inf_loop() is defined without _Noreturn, a promise that
 * nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the port of ja_cpu_reset() is
 * BOARD_RESET_PORT.
 */

/**
 * @file
 * The architecture's initialization and CPU control on x86_64: the
 * interrupt flag, halting and resetting the CPU.
 */

#include <ioports.h>
#include <errno.h>
#include <core/partition.h>

#include "gdt.h"
#include "interrupt.h"
#include "space.h"
#include <bsp/bsp.h>
#include <asp/arch.h>
#include <asp/arch.h>

/**
 * @funcname pok_arch_init
 *
 * @description
 * Initializes the architecture at boot (from entry.S, in 64-bit mode): the GDT,
 * the IDT, the board and the memory spaces.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_X86_64_POK_ARCH_INIT_01}: @p pok_arch_init() shall
 *   initialize the processor and the board at boot: the GDT and task state, the
 *   interrupt table, the board, and the memory spaces with paging.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_MEM_002}
 *   @traces_to{LLRQ_ARCH_X86_64_POK_ARCH_INIT_01}
 * - @hlrid{HLRQ_ARCH_X86_64_POK_ARCH_INIT_02}: @p pok_arch_init() shall be the
 *   first C function of the kernel, which the entry code calls in 64-bit mode
 *   after a Multiboot boot loader started the kernel.
 *   @traced_from{SRQ_JET_BOOT_001}
 *   @traces_to{LLRQ_ARCH_X86_64_POK_ARCH_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_X86_64_POK_ARCH_INIT_01}: @p pok_arch_init() shall call,
 *   in this order, @p ja_gdt_init(), @p ja_idt_init(), @p ja_bsp_init() and
 *   @p ja_space_init().
 *   @traced_from{HLRQ_ARCH_X86_64_POK_ARCH_INIT_01}
 * - @llrid{LLRQ_ARCH_X86_64_POK_ARCH_INIT_02}: @p pok_arch_init() shall be
 *   called once, by @p entry.S, before any other C function of the kernel.
 *   @traced_from{HLRQ_ARCH_X86_64_POK_ARCH_INIT_02}
 *
 * @design
 * 1. Call @p ja_gdt_init(). @llrref{LLRQ_ARCH_X86_64_POK_ARCH_INIT_01},
 *    @llrref{LLRQ_ARCH_X86_64_POK_ARCH_INIT_02}
 * 2. Call @p ja_idt_init(). @llrref{LLRQ_ARCH_X86_64_POK_ARCH_INIT_01}
 * 3. Call @p ja_bsp_init(). @llrref{LLRQ_ARCH_X86_64_POK_ARCH_INIT_01}
 * 4. Call @p ja_space_init(). @llrref{LLRQ_ARCH_X86_64_POK_ARCH_INIT_01}
 *
 * @calls
 * - ja_gdt_init()
 * - ja_idt_init()
 * - ja_bsp_init()
 * - ja_space_init()
 */
void pok_arch_init (void)
{
  ja_gdt_init ();
  ja_idt_init ();
  // As on (32-bit) x86, board first: it initializes the console.
  ja_bsp_init();
  ja_space_init();
}

/**
 * @funcname ja_preempt_disable
 *
 * @description
 * Disables interrupts (cli).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_X86_64_JA_PREEMPT_DISABLE_01}: @p ja_preempt_disable()
 *   shall disable the interrupts of the processor.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_ARCH_X86_64_JA_PREEMPT_DISABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_X86_64_JA_PREEMPT_DISABLE_01}: @p ja_preempt_disable()
 *   shall execute the instruction @p cli once.
 *   @traced_from{HLRQ_ARCH_X86_64_JA_PREEMPT_DISABLE_01}
 *
 * @design
 * 1. Execute the assembly code @p cli.
 *    @llrref{LLRQ_ARCH_X86_64_JA_PREEMPT_DISABLE_01}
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
  __asm__ volatile ("cli" ::: "memory");
}

/**
 * @funcname ja_preempt_enable
 *
 * @description
 * Enables interrupts (sti).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_X86_64_JA_PREEMPT_ENABLE_01}: @p ja_preempt_enable() shall
 *   enable the interrupts of the processor.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLE_01}: @p ja_preempt_enable() shall
 *   execute the instruction @p sti once.
 *   @traced_from{HLRQ_ARCH_X86_64_JA_PREEMPT_ENABLE_01}
 *
 * @design
 * 1. Execute the assembly code @p sti.
 *    @llrref{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLE_01}
 *
 * @calls
 * None.
 */
void ja_preempt_enable(void)
{
  __asm__ volatile ("sti" ::: "memory");
}

/**
 * @funcname get_flags
 *
 * @description
 * Reads RFLAGS.
 *
 * @return RFLAGS.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, uintptr_t, RFLAGS}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_GET_FLAGS_01}: @p get_flags() shall give the flags
 *   register of the processor.
 *   @traced_from{SRQ_JET_INT_007}
 *   @traces_to{LLRQ_ARCH_GET_FLAGS_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_GET_FLAGS_01}: @p get_flags() shall return the value of
 *   RFLAGS, taken with the instructions @p pushfq and @p pop.
 *   @traced_from{HLRQ_ARCH_GET_FLAGS_01}
 *
 * @design
 * 1. Execute the assembly code @p{pushfq;}. @llrref{LLRQ_ARCH_GET_FLAGS_01}
 * 2. Return @p ret. @llrref{LLRQ_ARCH_GET_FLAGS_01}
 *
 * @calls
 * None.
 */
static uintptr_t get_flags(void)
{
  uintptr_t ret;

  __asm__ volatile(
    "pushfq\n"
    "pop %0"
    : "=rm" (ret)
    :
    : "memory"
  );

  return ret;
}

/**
 * @funcname ja_preempt_enabled
 *
 * @description
 * Tells whether interrupts are enabled (the IF flag of RFLAGS).
 *
 * @return TRUE if they are enabled.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, uintptr_t, RFLAGS}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_01}: If the interrupts of the
 *   processor are enabled, @p ja_preempt_enabled() shall return true.
 *   @traced_from{SRQ_JET_INT_007}
 *   @traces_to{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_01}
 * - @hlrid{HLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_02}: If the interrupts of the
 *   processor are disabled, @p ja_preempt_enabled() shall return false.
 *   @traced_from{SRQ_JET_INT_007}
 *   @traces_to{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_02}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_01}: If bit 9 (IF) is set in the
 *   result of @p get_flags(), @p ja_preempt_enabled() shall return true.
 *   @traced_from{HLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_01}
 * - @llrid{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_02}: If bit 9 (IF) is not set in
 *   the result of @p get_flags(), @p ja_preempt_enabled() shall return false.
 *   @traced_from{HLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_02}
 *
 * @design
 * 1. Call @p get_flags(), and store the result in @p flags.
 *    @llrref{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_01},
 *    @llrref{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_02}
 * 2. Return @p{((flags & (1UL << 9)) != 0U)}.
 *    @llrref{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_01},
 *    @llrref{LLRQ_ARCH_X86_64_JA_PREEMPT_ENABLED_02}
 *
 * @calls
 * - get_flags()
 */
pok_bool_t ja_preempt_enabled(void)
{
  uintptr_t flags = get_flags();
  return ((flags & (1UL << 9)) != 0U);
}

/**
 * @funcname ja_inf_loop
 *
 * @description
 * Halts the CPU forever (hlt in a loop).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_X86_64_JA_INF_LOOP_01}: @p ja_inf_loop() shall halt the
 *   processor for ever.
 *   @traced_from{SRQ_JET_DBG_011, SRQ_JET_PART_007}
 *   @traces_to{LLRQ_ARCH_X86_64_JA_INF_LOOP_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_X86_64_JA_INF_LOOP_01}: @p ja_inf_loop() shall execute the
 *   instruction @p hlt again and again, without returning.
 *   @traced_from{HLRQ_ARCH_X86_64_JA_INF_LOOP_01}
 *
 * @design
 * 1. While @p true is true: @llrref{LLRQ_ARCH_X86_64_JA_INF_LOOP_01}
 *    1. Execute the assembly code @p hlt.
 *
 * @calls
 * None.
 */
void ja_inf_loop(void)
{
   while (true)
   {
      __asm__ volatile ("hlt");
   }
}

/**
 * @funcname ja_cpu_reset
 *
 * @description
 * Resets the CPU through the keyboard controller (pulse of the reset line once
 * its input buffer is empty).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{good, uint8_t, The keyboard controller's status}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ARCH_X86_64_JA_CPU_RESET_01}: @p ja_cpu_reset() shall reset the
 *   module through the keyboard controller.
 *   @traced_from{SRQ_JET_BSP_001, SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_ARCH_X86_64_JA_CPU_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_ARCH_X86_64_JA_CPU_RESET_01}: @p ja_cpu_reset() shall read the
 *   port @p{BOARD_RESET_PORT} with @p inb() until bit 1 (@p{0x02}) of the byte
 *   read is 0, then write @p{0xFE} to this port with @p outb() and call
 *   @p ja_inf_loop().
 *   @traced_from{HLRQ_ARCH_X86_64_JA_CPU_RESET_01}
 *
 * @design
 * 1. Set @p good to @p{0x02}. @llrref{LLRQ_ARCH_X86_64_JA_CPU_RESET_01}
 * 2. While @p{(good & 0x02U)} is not equal to @p{0U}:
 *    @llrref{LLRQ_ARCH_X86_64_JA_CPU_RESET_01}
 *    1. Set @p good to @p{inb(BOARD_RESET_PORT)}.
 * 3. Use the macro @p{outb(BOARD_RESET_PORT, 0xFE)}.
 *    @llrref{LLRQ_ARCH_X86_64_JA_CPU_RESET_01}
 * 4. Call @p ja_inf_loop(). @llrref{LLRQ_ARCH_X86_64_JA_CPU_RESET_01}
 *
 * @calls
 * - x86_inb()
 * - x86_outb()
 * - ja_inf_loop()
 */
void ja_cpu_reset(void)
{
    uint8_t good = 0x02;
    while ((good & 0x02U) != 0U) {
        good = inb(BOARD_RESET_PORT);
    }
    outb(BOARD_RESET_PORT, 0xFE);
    ja_inf_loop();
}
