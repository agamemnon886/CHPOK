/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/gdt.c to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; discarded
 * results are cast to void; internal linkage for file-local definitions;
 * loading the GDT and the task register are small inline-assembly
 * functions; deviations are documented where a guideline can't be
 * followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-13: the declaration of ja_gdt is moved
 * to kernel/arch/x86_64/gdt.h.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/gdt.c (the CPU support packages are in kernel/csps).
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * The GDT and TSS of x86_64: the TSS descriptor and the kernel stack of
 * interrupts from user space.
 */

#include <types.h>
#include <libc.h>

#include "gdt.h"
#include "tss.h"
#include "sysdesc.h"

static tss_t pok_tss __attribute__((aligned(16)));

/**
 * @funcname cpu_load_gdt
 *
 * @description
 * Loads the GDT register (lgdt).
 *
 * @params
 * @table
 * @row{desc, const sysdesc_t *, [in] The GDT's limit and base.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDT_CPU_LOAD_GDT_01}: @p cpu_load_gdt() shall load the global
 *   descriptor table register.
 *   @traced_from{SRQ_JET_MEM_002, SRQ_JET_MEM_012}
 *   @traces_to{LLRQ_GDT_CPU_LOAD_GDT_01}
 *
 * @llr
 * - @llrid{LLRQ_GDT_CPU_LOAD_GDT_01}: @p cpu_load_gdt() shall execute the
 *   instruction @p lgdt once with the descriptor at @p desc.
 *   @traced_from{HLRQ_GDT_CPU_LOAD_GDT_01}
 *
 * @design
 * 1. Execute the assembly code @p{lgdt %0}. @llrref{LLRQ_GDT_CPU_LOAD_GDT_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (this file): the GDT and the TSS are
 * described to the CPU by their addresses, as integers.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the functions below):
 * privileged instructions are written as GNU inline assembly, each isolated
 * in a small function.
 */
static void cpu_load_gdt(const sysdesc_t* desc)
{
   __asm__ volatile ("lgdt %0" : : "m" (*desc));
}

/**
 * @funcname cpu_load_task_register
 *
 * @description
 * Loads the task register (ltr).
 *
 * @params
 * @table
 * @row{selector, uint16_t, [in] The TSS selector.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDT_CPU_LOAD_TASK_REGISTER_01}: @p cpu_load_task_register()
 *   shall load the task register.
 *   @traced_from{SRQ_JET_MEM_012}
 *   @traces_to{LLRQ_GDT_CPU_LOAD_TASK_REGISTER_01}
 *
 * @llr
 * - @llrid{LLRQ_GDT_CPU_LOAD_TASK_REGISTER_01}: @p cpu_load_task_register()
 *   shall execute the instruction @p ltr once with @p selector.
 *   @traced_from{HLRQ_GDT_CPU_LOAD_TASK_REGISTER_01}
 *
 * @design
 * 1. Execute the assembly code @p{ltr %%w0}.
 *    @llrref{LLRQ_GDT_CPU_LOAD_TASK_REGISTER_01}
 *
 * @calls
 * None.
 */
static void cpu_load_task_register(uint16_t selector)
{
   __asm__ volatile ("ltr %w0" : : "r" (selector));
}

/**
 * @funcname ja_gdt_init
 *
 * @description
 * Initializes the TSS (no I/O permission bitmap), writes its descriptor into
 * the GDT, reloads the GDT with its 64-bit base and loads the task register.
 *
 * @globals
 * @table
 * @row{ja_gdt, uint64_t[], The GDT (entry.S)}
 * @row{pok_tss, tss_t, The TSS}
 * @endtable
 *
 * @locals
 * @table
 * @row{base, uint64_t, The TSS's address}
 * @row{limit, uint64_t, The TSS's limit}
 * @row{sysdesc, sysdesc_t, The GDT's limit and base}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDT_JA_GDT_INIT_01}: @p ja_gdt_init() shall set up the task
 *   state, without an I/O permission bitmap, so that interrupts from user mode
 *   switch to a kernel stack, and load the descriptor table and the task
 *   register.
 *   @traced_from{SRQ_JET_MEM_012, SRQ_JET_INT_001}
 *   @traces_to{LLRQ_GDT_JA_GDT_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_GDT_JA_GDT_INIT_01}: @p ja_gdt_init() shall set every byte of
 *   @p pok_tss to 0 with @p memset() and its @p iomap_base to the size of
 *   @p pok_tss, set @p{ja_gdt[GDT_TSS / 8]} to the low half of the 64-bit
 *   system descriptor of @p pok_tss (the limit: its size minus 1; the base: its
 *   address; the type @p{0x89}) and @p{ja_gdt[(GDT_TSS / 8) + 1]} to the bits
 *   63 to 32 of its address, call @p cpu_load_gdt() with a descriptor whose
 *   limit is @p{(7 * 8) - 1} and whose base is the address of @p ja_gdt, and
 *   then @p cpu_load_task_register() with @p{GDT_TSS}.
 *   @traced_from{HLRQ_GDT_JA_GDT_INIT_01}
 *
 * @design
 * 1. Set @p base to @p{(uint64_t)&pok_tss}. @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 2. Set @p limit to @p{sizeof(pok_tss) - 1U}. @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 3. Call @p memset() with the arguments the address of @p pok_tss, @p 0 and
 *    @p{sizeof(pok_tss)}. @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 4. Set @p pok_tss.iomap_base to @p{sizeof(pok_tss)}.
 *    @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 5. Set @p{ja_gdt[GDT_TSS / 8]} to
 *    @p{(limit & 0xffffU) | ((base & 0xffffffU) << 16) | (0x89ULL << 40) |}
 *    @p{(((limit >> 16) & 0xfU) << 48) | (((base >> 24) & 0xffU) << 56)}.
 *    @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 6. Set @p{ja_gdt[(GDT_TSS / 8) + 1]} to @p{base >> 32}.
 *    @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 7. Set @p sysdesc.limit to @p{(7 * 8) - 1}. @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 8. Set @p sysdesc.base to @p{(uint64_t)ja_gdt}.
 *    @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 9. Call @p cpu_load_gdt() with the address of @p sysdesc.
 *    @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 * 10. Call @p cpu_load_task_register() with the argument @p{GDT_TSS}.
 *     @llrref{LLRQ_GDT_JA_GDT_INIT_01}
 *
 * @calls
 * - memset()
 * - cpu_load_gdt()
 * - cpu_load_task_register()
 */
void ja_gdt_init(void)
{
   uint64_t base = (uint64_t)&pok_tss;
   uint64_t limit = sizeof(pok_tss) - 1U;
   sysdesc_t sysdesc;

   (void) memset(&pok_tss, 0, sizeof(pok_tss));
   /* No I/O permission bitmap: partitions run with IOPL 3 (see cswitch.S). */
   pok_tss.iomap_base = sizeof(pok_tss);

   /* Available 64-bit TSS, present. */
   ja_gdt[GDT_TSS / 8] = (limit & 0xffffU)
      | ((base & 0xffffffU) << 16)
      | (0x89ULL << 40)
      | (((limit >> 16) & 0xfU) << 48)
      | (((base >> 24) & 0xffU) << 56);
   ja_gdt[(GDT_TSS / 8) + 1] = base >> 32;

   /* Reload with the 64-bit base (entry.S has loaded a 32-bit one). */
   sysdesc.limit = (7 * 8) - 1;
   sysdesc.base = (uint64_t)ja_gdt;
   cpu_load_gdt(&sysdesc);

   cpu_load_task_register(GDT_TSS);
}

/**
 * @funcname ja_tss_set_rsp0
 *
 * @description
 * Sets the kernel stack of the next interrupt from user space (RSP0 of the
 * TSS).
 *
 * @params
 * @table
 * @row{rsp0, uint64_t, [in] The stack pointer.}
 * @endtable
 *
 * @globals
 * @table
 * @row{pok_tss, tss_t, The TSS}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDT_JA_TSS_SET_RSP0_01}: @p ja_tss_set_rsp0() shall set the
 *   kernel stack that the next interrupt from user mode uses.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_THR_023}
 *   @traces_to{LLRQ_GDT_JA_TSS_SET_RSP0_01}
 *
 * @llr
 * - @llrid{LLRQ_GDT_JA_TSS_SET_RSP0_01}: @p ja_tss_set_rsp0() shall set
 *   @p pok_tss.rsp0 to @p rsp0.
 *   @traced_from{HLRQ_GDT_JA_TSS_SET_RSP0_01}
 *
 * @design
 * 1. Set @p pok_tss.rsp0 to @p rsp0. @llrref{LLRQ_GDT_JA_TSS_SET_RSP0_01}
 *
 * @calls
 * None.
 */
void ja_tss_set_rsp0(uint64_t rsp0)
{
   pok_tss.rsp0 = rsp0;
}
