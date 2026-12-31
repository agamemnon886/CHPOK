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
 * kernel/arch/x86/interrupt.c to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; loading the IDT
 * and reading CR2 are small inline-assembly functions; the gate fields
 * are assigned with casts to their widths; deviations are documented
 * where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the exception
 * table is defined in the function that uses it; operands of mixed
 * precedence are parenthesized; deviations are documented where a
 * guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-04: with the GDB server, every
 * interrupt frame is saved in global_thread_stack (and the previous one is
 * restored when an interrupt of kernel code returns), user space may
 * execute int3, and debug and breakpoint exceptions go to the GDB server
 * first.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-13: interrupt_frame is used by its
 * typedef name; the macros, the types and the declarations of the entry stubs
 * are moved to kernel/arch/x86_64/interrupt.h; the type of the table of the
 * exceptions is the typedef exception_info_t.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/interrupt.c (the CPU support packages are in
 * kernel/csps).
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
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator; the C17
 * spelling __asm__ of the keyword asm.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE). Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: an exception in the kernel is
 * reported on the console directly, after the text in the output buffer.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: an exception can be a signal for
 * the process (raise_signal()), and a process takes a signal on the way back to
 * user mode.
 */

/**
 * @file
 * Interrupts and exceptions on x86_64: the IDT and the common interrupt
 * handler (syscalls, the timer, GDB traps, exceptions).
 */

#include <libc.h>
#include <core/debug.h>
#include <core/error.h>
#include <core/sched.h>
#include <core/signal.h>
#include <bsp/bsp.h>
#include <gdb.h>

#include "interrupt.h"
#include "gdt.h"
#include "sysdesc.h"

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): the kernel stack of a thread
 * starts right after its interrupt frame, at frame + 1.
 */

static idt_entry_t pok_idt[IDT_SIZE] __attribute__((aligned(16)));


/**
 * @funcname cpu_load_idt
 *
 * @description
 * Loads the IDT register (lidt).
 *
 * @params
 * @table
 * @row{desc, const sysdesc_t *, [in] The IDT's limit and base.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_CPU_LOAD_IDT_01}: @p cpu_load_idt() shall load the
 *   interrupt descriptor table register.
 *   @traced_from{SRQ_JET_INT_001}
 *   @traces_to{LLRQ_INTERRUPT_CPU_LOAD_IDT_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_CPU_LOAD_IDT_01}: @p cpu_load_idt() shall execute the
 *   instruction @p lidt once with the descriptor at @p desc.
 *   @traced_from{HLRQ_INTERRUPT_CPU_LOAD_IDT_01}
 *
 * @design
 * 1. Execute the assembly code @p{lidt %0}.
 *    @llrref{LLRQ_INTERRUPT_CPU_LOAD_IDT_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.1 and Rule 11.4 deviation (this file): the IDT and
 * its gates are described to the CPU by addresses, as integers: the
 * address of the table and of each interrupt stub, and the kernel stack
 * pointer of the interrupted thread.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the functions below):
 * privileged instructions are written as GNU inline assembly, each isolated
 * in a small function.
 */
static void cpu_load_idt(const sysdesc_t* desc)
{
   __asm__ volatile ("lidt %0" : : "m" (*desc));
}

/**
 * @funcname cpu_read_cr2
 *
 * @description
 * Reads CR2: the address of the last page fault.
 *
 * @return CR2.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cr2, uint64_t, CR2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_CPU_READ_CR2_01}: @p cpu_read_cr2() shall give the
 *   address of the last page fault.
 *   @traced_from{SRQ_JET_INT_003}
 *   @traces_to{LLRQ_INTERRUPT_CPU_READ_CR2_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_CPU_READ_CR2_01}: @p cpu_read_cr2() shall return the
 *   value of CR2.
 *   @traced_from{HLRQ_INTERRUPT_CPU_READ_CR2_01}
 *
 * @design
 * 1. Execute the assembly code @p{mov %%%cr2, %0}.
 *    @llrref{LLRQ_INTERRUPT_CPU_READ_CR2_01}
 * 2. Return @p cr2. @llrref{LLRQ_INTERRUPT_CPU_READ_CR2_01}
 *
 * @calls
 * None.
 */
static uint64_t cpu_read_cr2(void)
{
   uint64_t cr2;

   __asm__ volatile ("mov %%cr2, %0" : "=r" (cr2));
   return cr2;
}

/**
 * @funcname idt_set_gate
 *
 * @description
 * Writes an interrupt gate of the IDT (interrupts disabled on entry).
 *
 * @params
 * @table
 * @row{index, uint32_t, [in] The vector.}
 * @row{entry, void (*)(void), [in] The entry stub.}
 * @row{dpl, uint32_t, [in] The privilege level that may use it with int (3:
 *   user space).}
 * @endtable
 *
 * @globals
 * @table
 * @row{pok_idt, idt_entry_t[256], The IDT}
 * @endtable
 *
 * @locals
 * @table
 * @row{offset, uint64_t, The stub's address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_IDT_SET_GATE_01}: @p idt_set_gate() shall make a
 *   vector of the interrupt table enter the kernel at a handler, with
 *   interrupts disabled, from the privilege levels that the gate allows.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_SYS_002}
 *   @traces_to{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_IDT_SET_GATE_01}: @p idt_set_gate() shall set, in
 *   @p{pok_idt[index]}, @p offset_low to the bits 15 to 0 of the address
 *   @p entry, @p offset_mid to its bits 31 to 16 and @p offset_high to its bits
 *   63 to 32, @p selector to @p{GDT_KERNEL_CODE}, @p ist to 0, @p type_attr to
 *   @p{IDT_INTERRUPT_GATE(dpl)} and @p reserved to 0.
 *   @traced_from{HLRQ_INTERRUPT_IDT_SET_GATE_01}
 *
 * @design
 * 1. Set @p offset to @p{(uint64_t)entry}.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 2. Set @p{pok_idt[index].offset_low} to @p{(uint16_t) (offset & 0xFFFFU)}.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 3. Set @p{pok_idt[index].selector} to @p{GDT_KERNEL_CODE}.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 4. Set @p{pok_idt[index].ist} to @p 0.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 5. Set @p{pok_idt[index].type_attr} to @p{IDT_INTERRUPT_GATE(dpl)}.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 6. Set @p{pok_idt[index].offset_mid} to
 *    @p{(uint16_t) ((offset >> 16) & 0xFFFFU)}.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 7. Set @p{pok_idt[index].offset_high} to @p{(uint32_t) (offset >> 32)}.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 * 8. Set @p{pok_idt[index].reserved} to @p 0.
 *    @llrref{LLRQ_INTERRUPT_IDT_SET_GATE_01}
 *
 * @calls
 * None.
 */
static void idt_set_gate(uint32_t index, void (*entry)(void), uint32_t dpl)
{
   uint64_t offset = (uint64_t)entry;

   pok_idt[index].offset_low = (uint16_t) (offset & 0xFFFFU);
   pok_idt[index].selector = GDT_KERNEL_CODE;
   pok_idt[index].ist = 0;
   pok_idt[index].type_attr = IDT_INTERRUPT_GATE(dpl);
   pok_idt[index].offset_mid = (uint16_t) ((offset >> 16) & 0xFFFFU);
   pok_idt[index].offset_high = (uint32_t) (offset >> 32);
   pok_idt[index].reserved = 0;
}

/**
 * @funcname ja_idt_init
 *
 * @description
 * Fills the IDT with the stubs of interrupt_entries.S, the syscall gate open to
 * user space (and int3 with GDB), and loads it.
 *
 * @globals
 * @table
 * @row{ja_interrupt_stubs, void (*const[48])(void), The entry stubs of the
 *   vectors (interrupt_entries.S)}
 * @row{pok_idt, idt_entry_t[256], The IDT}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The vector}
 * @row{sysdesc, sysdesc_t, The IDT's limit and base}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_JA_IDT_INIT_01}: @p ja_idt_init() shall set up the
 *   interrupt table: every exception and interrupt vector enters the common
 *   handler of the kernel, and the system call vector and the breakpoint vector
 *   may be raised from user mode.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_SYS_002}
 *   @traces_to{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_JA_IDT_INIT_01}: @p ja_idt_init() shall set every
 *   byte of @p pok_idt to 0 with @p memset(), call @p idt_set_gate() with @p i,
 *   @p{ja_interrupt_stubs[i]} and 0 for each @p i from 0 to
 *   @p{IRQ_VECTOR_LAST}, then with @p{EXCEPTION_SYSCALL},
 *   @p ja_interrupt_stub_syscall and 3, and with @p{EXCEPTION_BREAKPOINT},
 *   @p{ja_interrupt_stubs[EXCEPTION_BREAKPOINT]} and 3, and then call
 *   @p cpu_load_idt() with a descriptor whose limit is the size of @p pok_idt
 *   minus 1 and whose base is the address of @p pok_idt.
 *   @traced_from{HLRQ_INTERRUPT_JA_IDT_INIT_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p pok_idt, @p 0 and
 *    @p{sizeof(pok_idt)}. @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 * 2. Set @p i to @p 0; then while @p i is less than or equal to
 *    @p{IRQ_VECTOR_LAST}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 *    1. Call @p idt_set_gate() with the arguments @p i,
 *       @p{ja_interrupt_stubs[i]} and @p 0.
 * 3. Call @p idt_set_gate() with the arguments @p{EXCEPTION_SYSCALL},
 *    @p ja_interrupt_stub_syscall and @p 3.
 *    @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 * 4. Call @p idt_set_gate() with the arguments @p{EXCEPTION_BREAKPOINT},
 *    @p{ja_interrupt_stubs[EXCEPTION_BREAKPOINT]} and @p 3.
 *    @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 * 5. Set @p sysdesc.limit to @p{sizeof(pok_idt) - 1U}.
 *    @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 * 6. Set @p sysdesc.base to @p{(uint64_t)pok_idt}.
 *    @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 * 7. Call @p cpu_load_idt() with the address of @p sysdesc.
 *    @llrref{LLRQ_INTERRUPT_JA_IDT_INIT_01}
 *
 * @calls
 * - memset()
 * - idt_set_gate()
 * - cpu_load_idt()
 */
void ja_idt_init(void)
{
   sysdesc_t sysdesc;

   (void) memset(pok_idt, 0, sizeof(pok_idt));

   for (uint32_t i = 0; i <= IRQ_VECTOR_LAST; i++) {
      idt_set_gate(i, ja_interrupt_stubs[i], 0);
   }

   // The only gate user space may use.
   idt_set_gate(EXCEPTION_SYSCALL, ja_interrupt_stub_syscall, 3);
#ifdef POK_NEEDS_GDB
   // Breakpoints inserted by GDB into partitions: int3 checks the DPL.
   idt_set_gate(EXCEPTION_BREAKPOINT,
      ja_interrupt_stubs[EXCEPTION_BREAKPOINT], 3);
#endif /* POK_NEEDS_GDB */

   sysdesc.limit = sizeof(pok_idt) - 1U;
   sysdesc.base = (uint64_t)pok_idt;
   cpu_load_idt(&sysdesc);
}


/**
 * @funcname dump_registers
 *
 * @description
 * Prints the registers of an interrupt frame (debug output).
 *
 * @params
 * @table
 * @row{frame, const interrupt_frame *, [in] The frame.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_DUMP_REGISTERS_01}: @p dump_registers() shall print
 *   the registers of an interrupt frame when the kernel is built with debug
 *   output.
 *   @traced_from{SRQ_JET_INT_004}
 *   @traces_to{LLRQ_INTERRUPT_DUMP_REGISTERS_01}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_DUMP_REGISTERS_01}: @p dump_registers() shall call
 *   @p printf_debug() four times: with @p{"CS: %%lx, SS: %%lx, RFLAGS: %%lx\n"}
 *   and @p cs, @p ss and @p rflags of @p frame; with
 *   @p{"RIP: %%lx, RSP: %%lx, RBP: %%lx, ErrorCode: %%lx\n"} and @p rip,
 *   @p rsp, @p rbp and @p error of @p frame; with
 *   @p{"RAX: %%lx, RBX: %%lx, RCX: %%lx, RDX: %%lx\n"} and @p rax, @p rbx,
 *   @p rcx and @p rdx of @p frame; and with @p{"RSI: %%lx, RDI: %%lx\n"} and
 *   @p rsi and @p rdi of @p frame.
 *   @traced_from{HLRQ_INTERRUPT_DUMP_REGISTERS_01}
 *
 * @design
 * 1. Evaluate @p{printf_debug("CS: %%lx, SS: %%lx, RFLAGS: %%lx\n", (unsigned}
 *    @p{long)frame->cs, (unsigned long)frame->ss, (unsigned
 *    long)frame->rflags)}. @llrref{LLRQ_INTERRUPT_DUMP_REGISTERS_01}
 * 2. Evaluate
 *    @p{printf_debug("RIP: %%lx, RSP: %%lx, RBP: %%lx, ErrorCode: %%lx\n",}
 *    @p{(unsigned}
 *    @p{long)frame->rip, (unsigned long)frame->rsp, (unsigned long)frame->rbp,}
 *    @p{(unsigned long)frame->error)}.
 *    @llrref{LLRQ_INTERRUPT_DUMP_REGISTERS_01}
 * 3. Evaluate
 *    @p{printf_debug("RAX: %%lx, RBX: %%lx, RCX: %%lx, RDX: %%lx\n", (unsigned}
 *    @p{long)frame->rax, (unsigned long)frame->rbx, (unsigned long)frame->rcx,}
 *    @p{(unsigned long)frame->rdx)}. @llrref{LLRQ_INTERRUPT_DUMP_REGISTERS_01}
 * 4. Evaluate
 *    @p{printf_debug("RSI: %%lx, RDI: %%lx\n", (unsigned long)frame->rsi,}
 *    @p{(unsigned long)frame->rdi)}. @llrref{LLRQ_INTERRUPT_DUMP_REGISTERS_01}
 *
 * @calls
 * - printf()
 */
static void dump_registers(const interrupt_frame* frame)
{
   printf_debug("CS: %lx, SS: %lx, RFLAGS: %lx\n",
      (unsigned long)frame->cs, (unsigned long)frame->ss, (unsigned long)frame->rflags);
   printf_debug("RIP: %lx, RSP: %lx, RBP: %lx, ErrorCode: %lx\n",
      (unsigned long)frame->rip, (unsigned long)frame->rsp,
      (unsigned long)frame->rbp, (unsigned long)frame->error);
   printf_debug("RAX: %lx, RBX: %lx, RCX: %lx, RDX: %lx\n",
      (unsigned long)frame->rax, (unsigned long)frame->rbx,
      (unsigned long)frame->rcx, (unsigned long)frame->rdx);
   printf_debug("RSI: %lx, RDI: %lx\n",
      (unsigned long)frame->rsi, (unsigned long)frame->rdi);
}

/**
 * @funcname process_exception
 *
 * @description
 * Handles an exception: prints it, raises its health monitoring error; an
 * exception in the kernel is fatal.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in] The frame.}
 * @row{from_user, pok_bool_t, [in] Whether it came from user space.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cr2, uint64_t, The page fault address}
 * @row{error_id, pok_error_id_t, Its error}
 * @row{exceptions, static const exception_info_t[32], The name and error of
 *   each exception}
 * @row{name, const char *, The exception's name}
 * @row{vector, uint32_t, The vector}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_01}: If the exception is a division
 *   by zero (vector 0), @p process_exception() shall raise the error
 *   @p{POK_ERROR_ID_NUMERIC_ERROR} of the partition, at the address of the
 *   instruction.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001, SRQ_JET_MEM_013}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_02, LLRQ_INTERRUPT_PROCESS_EXCEPTION_03,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_02}: @p process_exception() shall
 *   stop the kernel after an exception in the kernel itself.
 *   @traced_from{SRQ_JET_INT_004, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_05,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_06}
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_03}: If the exception is a debug
 *   exception, an NMI, a breakpoint, an invalid opcode, an unavailable
 *   coprocessor or a general protection fault (vectors 1, 2, 3, 6, 7 and 13),
 *   @p process_exception() shall raise the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the partition, at the address of the
 *   instruction.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_03, LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_04}: If the exception is an
 *   overflow (vector 4), @p process_exception() shall raise the error
 *   @p{POK_ERROR_ID_STACK_OVERFLOW} of the partition, at the address of the
 *   instruction.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_05}: If the exception is a bound
 *   range fault, a coprocessor segment overrun, an invalid TSS, a segment that
 *   is not present, a stack segment fault or a page fault (vectors 5, 9, 10,
 *   11, 12 and 14), @p process_exception() shall raise the error
 *   @p{POK_ERROR_ID_MEMORY_VIOLATION} of the partition, at the address of the
 *   instruction.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001, SRQ_JET_MEM_013}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_03, LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_06}: If the exception is a double
 *   fault (vector 8) or has no entry in the table of the exceptions,
 *   @p process_exception() shall raise the error @p{POK_ERROR_ID_UNHANDLED_INT}
 *   of the partition, at the address of the instruction.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_02, LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * - @hlrid{HLRQ_INTERRUPT_PROCESS_EXCEPTION_07}: If the exception is an FPU
 *   fault, an alignment check fault, a machine check or a SIMD fault (vectors
 *   16, 17, 18 and 19), @p process_exception() shall raise the error
 *   @p{POK_ERROR_ID_HARDWARE_FAULT} of the partition, at the address of the
 *   instruction.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01}: If the vector of @p frame has
 *   an entry in @p exceptions, @p process_exception() shall take the name and
 *   the error of the entry, and call @p pok_raise_error() once with the error,
 *   @p from_user and @p rip of @p frame as the address. The entries are: 0
 *   @p{"divide by zero error"}, @p{POK_ERROR_ID_NUMERIC_ERROR}; 1 @p{"debug"},
 *   2 @p{"NMI fault"}, 3 @p{"breakpoint"}, 6 @p{"invalid opcode fault"}, 7
 *   @p{"no math coprocessor fault"} and 13 @p{"general protection fault"},
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST}; 4 @p{"overflow"},
 *   @p{POK_ERROR_ID_STACK_OVERFLOW}; 5 @p{"bound range fault"}, 9
 *   @p{"copseg overrun fault"}, 10 @p{"invalid TSS fault"}, 11
 *   @p{"segment not present fault"}, 12 @p{"stack segment fault"} and 14
 *   @p{"pagefault"}, @p{POK_ERROR_ID_MEMORY_VIOLATION}; 8 @p{"double fault"},
 *   @p{POK_ERROR_ID_UNHANDLED_INT}; 16 @p{"FPU fault"}, 17
 *   @p{"alignement check fault"}, 18 @p{"machine check fault"} and 19
 *   @p{"SIMD fault"}, @p{POK_ERROR_ID_HARDWARE_FAULT}.
 *   @traced_from{HLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_03, HLRQ_INTERRUPT_PROCESS_EXCEPTION_04,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_05, HLRQ_INTERRUPT_PROCESS_EXCEPTION_06,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_07}
 * - @llrid{LLRQ_INTERRUPT_PROCESS_EXCEPTION_02}: If the vector of @p frame has
 *   no entry in @p exceptions (the name of its element is NULL),
 *   @p process_exception() shall take the name @p{"reserved"} and call
 *   @p pok_raise_error() once with @p{POK_ERROR_ID_UNHANDLED_INT}, @p from_user
 *   and @p rip of @p frame as the address.
 *   @traced_from{HLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_06}
 * - @llrid{LLRQ_INTERRUPT_PROCESS_EXCEPTION_03}: If the vector of @p frame is
 *   14, @p process_exception() shall call, before @p pok_raise_error(),
 *   @p dump_registers() with @p frame and then @p printf_debug() with
 *   @p{"[KERNEL] Raise exception %%s at 0x%%lx. RIP=0x%%lx\n"}, the name, the
 *   result of @p cpu_read_cr2() and @p rip of @p frame.
 *   @traced_from{HLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_03, HLRQ_INTERRUPT_PROCESS_EXCEPTION_05}
 * - @llrid{LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}: If the vector of @p frame is
 *   not 14, @p process_exception() shall call, before @p pok_raise_error(),
 *   @p dump_registers() with @p frame and then @p printf_debug() with
 *   @p{"[KERNEL] Raise exception %%s. RIP=0x%%lx\n"}, the name and @p rip of
 *   @p frame, without calling @p cpu_read_cr2().
 *   @traced_from{HLRQ_INTERRUPT_PROCESS_EXCEPTION_01,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_03, HLRQ_INTERRUPT_PROCESS_EXCEPTION_04,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_05, HLRQ_INTERRUPT_PROCESS_EXCEPTION_06,
 *     HLRQ_INTERRUPT_PROCESS_EXCEPTION_07}
 * - @llrid{LLRQ_INTERRUPT_PROCESS_EXCEPTION_05}: If and only if @p from_user is
 *   false, @p process_exception() shall call @p pok_fatal() with
 *   @p{"Unrecoverable exception in kernel"} after @p pok_raise_error().
 *   @traced_from{HLRQ_INTERRUPT_PROCESS_EXCEPTION_02}
 * - @llrid{LLRQ_INTERRUPT_PROCESS_EXCEPTION_06}: If and only if @p from_user is
 *   false, @p process_exception() shall call @p jet_console_set_direct() with
 *   @p{TRUE} before @p dump_registers().
 *   @traced_from{HLRQ_INTERRUPT_PROCESS_EXCEPTION_02}
 *
 * @design
 * 1. Set @p vector to @p{frame->vector}.
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01},
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_02},
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_03},
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * 2. If @p{exceptions[vector].name} is not NULL:
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01}
 *    1. Set @p name to @p{exceptions[vector].name}.
 *    2. Set @p error_id to @p{exceptions[vector].error_id}.
 * 3. Otherwise: @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_02}
 *    1. Set @p name to @p{"reserved"}.
 *    2. Set @p error_id to @p{POK_ERROR_ID_UNHANDLED_INT}.
 * 4. If @p from_user is false: @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_06}
 *    1. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 * 5. Call @p dump_registers() with the argument @p frame.
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_03},
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 * 6. If @p vector is equal to @p{14U}:
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_03}
 *    1. Call @p cpu_read_cr2(), and store the result in @p cr2.
 *    2. Evaluate @p{printf_debug("[KERNEL] Raise exception %%s at 0x%%lx.
 *       RIP=0x%%lx\n",}
 *       @p{name, (unsigned long)cr2, (unsigned long)frame->rip)}.
 * 7. Otherwise: @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_04}
 *    1. Evaluate
 *       @p{printf_debug("[KERNEL] Raise exception %%s. RIP=0x%%lx\n", name,}
 *       @p{(unsigned long)frame->rip)}.
 * 8. Call @p pok_raise_error() with the arguments @p error_id, @p from_user and
 *    @p{(void*)frame->rip}. @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_01},
 *    @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_02}
 * 9. If @p from_user is false: @llrref{LLRQ_INTERRUPT_PROCESS_EXCEPTION_05}
 *    1. Call @p pok_fatal() with the argument
 *       @p{"Unrecoverable exception in kernel"}.
 *
 * @calls
 * - jet_console_set_direct()
 * - dump_registers()
 * - cpu_read_cr2()
 * - printf()
 * - pok_raise_error()
 * - pok_fatal()
 */
static void process_exception(interrupt_frame* frame, pok_bool_t from_user)
{
   /* Same mapping as for (32-bit) x86. */
   static const exception_info_t exceptions[EXCEPTION_COUNT] =
   {
      [0] = {"divide by zero error", POK_ERROR_ID_NUMERIC_ERROR},
      [1] = {"debug", POK_ERROR_ID_ILLEGAL_REQUEST},
      [2] = {"NMI fault", POK_ERROR_ID_ILLEGAL_REQUEST},
      [3] = {"breakpoint", POK_ERROR_ID_ILLEGAL_REQUEST},
      [4] = {"overflow", POK_ERROR_ID_STACK_OVERFLOW},
      [5] = {"bound range fault", POK_ERROR_ID_MEMORY_VIOLATION},
      [6] = {"invalid opcode fault", POK_ERROR_ID_ILLEGAL_REQUEST},
      [7] = {"no math coprocessor fault", POK_ERROR_ID_ILLEGAL_REQUEST},
      [8] = {"double fault", POK_ERROR_ID_UNHANDLED_INT},
      [9] = {"copseg overrun fault", POK_ERROR_ID_MEMORY_VIOLATION},
      [10] = {"invalid TSS fault", POK_ERROR_ID_MEMORY_VIOLATION},
      [11] = {"segment not present fault", POK_ERROR_ID_MEMORY_VIOLATION},
      [12] = {"stack segment fault", POK_ERROR_ID_MEMORY_VIOLATION},
      [13] = {"general protection fault", POK_ERROR_ID_ILLEGAL_REQUEST},
      [14] = {"pagefault", POK_ERROR_ID_MEMORY_VIOLATION},
      [16] = {"FPU fault", POK_ERROR_ID_HARDWARE_FAULT},
      [17] = {"alignement check fault", POK_ERROR_ID_HARDWARE_FAULT},
      [18] = {"machine check fault", POK_ERROR_ID_HARDWARE_FAULT},
      [19] = {"SIMD fault", POK_ERROR_ID_HARDWARE_FAULT},
   };

   uint32_t vector = frame->vector;
   const char* name;
   pok_error_id_t error_id;

   if (exceptions[vector].name != NULL) {
      name = exceptions[vector].name;
      error_id = exceptions[vector].error_id;
   } else {
      name = "reserved";
      error_id = POK_ERROR_ID_UNHANDLED_INT;
   }

   if (!from_user)
   {
      // The kernel stops: no timer interrupt empties the output buffer.
      jet_console_set_direct(TRUE);
   }
   dump_registers(frame);
   if (vector == 14U)
   {
      uint64_t cr2 = cpu_read_cr2();
      printf_debug("[KERNEL] Raise exception %s at 0x%lx. RIP=0x%lx\n",
         name, (unsigned long)cr2, (unsigned long)frame->rip);
   }
   else
   {
      printf_debug("[KERNEL] Raise exception %s. RIP=0x%lx\n",
         name, (unsigned long)frame->rip);
   }

   /* MISRA C:2025 Rule 11.6 deviation: the faulting instruction address is
    * reported as a pointer. */
   pok_raise_error(error_id, from_user, (void*)frame->rip);

   if (!from_user)
   {
      // Returning would re-execute the faulting instruction.
      pok_fatal("Unrecoverable exception in kernel");
   }
}

/**
 * @funcname raise_signal
 *
 * @description
 * Lets the library of the interrupted process handle an exception as a signal,
 * if it wants that.
 *
 * A general protection exception has no address: the processor raises it for an
 * address that is not canonical, but also for a privileged instruction.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @endtable
 *
 * @return TRUE if the library handles it; FALSE if the health monitor has to do
 *         it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uint64_t, The address of the mistake}
 * @row{cause, jet_signal_cause_e, The mistake}
 * @row{is_signal, pok_bool_t, Whether the exception can be a signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_RAISE_SIGNAL_01}: If the exception is a division
 *   exception, an invalid opcode, a general protection exception or a page
 *   fault, and the library handles the mistake that it stands for,
 *   @p raise_signal() shall let the process go on in the library and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_INTERRUPT_RAISE_SIGNAL_01, LLRQ_INTERRUPT_RAISE_SIGNAL_02,
 *     LLRQ_INTERRUPT_RAISE_SIGNAL_03, LLRQ_INTERRUPT_RAISE_SIGNAL_04}
 * - @hlrid{HLRQ_INTERRUPT_RAISE_SIGNAL_02}: If the library does not handle this
 *   mistake, @p raise_signal() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_INTERRUPT_RAISE_SIGNAL_01, LLRQ_INTERRUPT_RAISE_SIGNAL_02,
 *     LLRQ_INTERRUPT_RAISE_SIGNAL_03, LLRQ_INTERRUPT_RAISE_SIGNAL_04}
 * - @hlrid{HLRQ_INTERRUPT_RAISE_SIGNAL_03}: If it is another exception,
 *   @p raise_signal() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_INTERRUPT_RAISE_SIGNAL_05}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_RAISE_SIGNAL_01}: If the vector of @p frame is
 *   @p{EXCEPTION_DIVISION}, @p raise_signal() shall return the result of
 *   @p jet_signal_fault() for @p frame, @p{JET_SIGNAL_CAUSE_DIVISION} and
 *   @p rip of @p frame.
 *   @traced_from{HLRQ_INTERRUPT_RAISE_SIGNAL_01,
 *     HLRQ_INTERRUPT_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_INTERRUPT_RAISE_SIGNAL_02}: If the vector is
 *   @p{EXCEPTION_INVALID_OPCODE}, @p raise_signal() shall return the result of
 *   @p jet_signal_fault() for @p frame, @p{JET_SIGNAL_CAUSE_INSTRUCTION} and
 *   @p rip of @p frame.
 *   @traced_from{HLRQ_INTERRUPT_RAISE_SIGNAL_01,
 *     HLRQ_INTERRUPT_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_INTERRUPT_RAISE_SIGNAL_03}: If the vector is
 *   @p{EXCEPTION_PROTECTION}, @p raise_signal() shall return the result of
 *   @p jet_signal_fault() for @p frame, @p{JET_SIGNAL_CAUSE_ADDRESS} and 0.
 *   @traced_from{HLRQ_INTERRUPT_RAISE_SIGNAL_01,
 *     HLRQ_INTERRUPT_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_INTERRUPT_RAISE_SIGNAL_04}: If the vector is
 *   @p{EXCEPTION_PAGE_FAULT}, @p raise_signal() shall return the result of
 *   @p jet_signal_fault() for @p frame, @p{JET_SIGNAL_CAUSE_ADDRESS} and the
 *   address that @p cpu_read_cr2() returns.
 *   @traced_from{HLRQ_INTERRUPT_RAISE_SIGNAL_01,
 *     HLRQ_INTERRUPT_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_INTERRUPT_RAISE_SIGNAL_05}: If the vector is none of these,
 *   @p raise_signal() shall return @p{FALSE} without calling
 *   @p jet_signal_fault().
 *   @traced_from{HLRQ_INTERRUPT_RAISE_SIGNAL_03}
 *
 * @design
 * 1. Set @p cause to @p{JET_SIGNAL_CAUSE_ADDRESS}.
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_04}
 * 2. Set @p address to @p{frame->rip}. @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_02}
 * 3. Set @p is_signal to @p{TRUE}. @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_04}
 * 4. Depending on @p{frame->vector}: @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_04},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_05}
 *    1. Case @p{EXCEPTION_DIVISION}: @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_01}
 *       1. Set @p cause to @p{JET_SIGNAL_CAUSE_DIVISION}.
 *       2. Leave the switch.
 *    2. Case @p{EXCEPTION_INVALID_OPCODE}:
 *       @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_02}
 *       1. Set @p cause to @p{JET_SIGNAL_CAUSE_INSTRUCTION}.
 *       2. Leave the switch.
 *    3. Case @p{EXCEPTION_PROTECTION}: @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_03}
 *       1. Set @p address to @p{0U}.
 *       2. Leave the switch.
 *    4. Case @p{EXCEPTION_PAGE_FAULT}: @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_04}
 *       1. Set @p address to @p{cpu_read_cr2()}.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_05}
 *       1. Set @p is_signal to @p{FALSE}.
 *       2. Leave the switch.
 * 5. Return whether @p is_signal is true and
 *    @p{jet_signal_fault(frame, cause, address)} is true.
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_04},
 *    @llrref{LLRQ_INTERRUPT_RAISE_SIGNAL_05}
 *
 * @calls
 * - cpu_read_cr2()
 * - jet_signal_fault()
 */
static pok_bool_t raise_signal(interrupt_frame* frame)
{
   jet_signal_cause_e cause = JET_SIGNAL_CAUSE_ADDRESS;
   uint64_t address = frame->rip;
   pok_bool_t is_signal = TRUE;

   switch (frame->vector)
   {
      case EXCEPTION_DIVISION:
         cause = JET_SIGNAL_CAUSE_DIVISION;
         break;
      case EXCEPTION_INVALID_OPCODE:
         cause = JET_SIGNAL_CAUSE_INSTRUCTION;
         break;
      case EXCEPTION_PROTECTION:
         // The processor doesn't say which address it is.
         address = 0U;
         break;
      case EXCEPTION_PAGE_FAULT:
         address = cpu_read_cr2();
         break;
      default:
         is_signal = FALSE;
         break;
   }

   return is_signal && jet_signal_fault(frame, cause, address);
}

/**
 * @funcname ja_interrupt_handler
 *
 * @description
 * The common interrupt handler (from interrupt_entries.S): a syscall, the
 * timer, a spurious IRQ, a GDB trap or an exception, which can be a signal for
 * the process; on the way back to user space it lets the process take a signal,
 * sets the kernel stack of the thread that returns and restores its FP
 * registers.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The interrupt frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{global_thread_stack, interrupt_frame *, The frame of the interrupted
 *   thread, for the GDB server}
 * @endtable
 *
 * @locals
 * @table
 * @row{from_user, pok_bool_t, Whether it came from user space}
 * @row{handled, pok_bool_t, Whether GDB or the library of the process handled
 *   it}
 * @row{previous_frame, interrupt_frame *, The frame before}
 * @row{vector, uint64_t, The vector}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}: @p ja_interrupt_handler()
 *   shall dispatch an interrupt or exception: a system call, the timer tick, a
 *   spurious interrupt of the board (ignored), a trap of the debugger, or an
 *   exception.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_INT_006, SRQ_JET_SYS_002}
 *   @traces_to{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_03,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_04,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_05,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08,
 *     LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 * - @hlrid{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02}: @p ja_interrupt_handler()
 *   shall, on the way back to user mode, set the kernel stack of the next
 *   interrupt and put the floating point state of the current process into the
 *   processor.
 *   @traced_from{SRQ_JET_SYS_007, SRQ_JET_THR_023, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_09}
 * - @hlrid{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_03}: @p ja_interrupt_handler()
 *   shall, on the way back to user mode, let the current process take a signal
 *   that its library has for it.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_09}
 * - @hlrid{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_04}: @p ja_interrupt_handler()
 *   shall not report an exception of a process as an error if its library
 *   handles it as a signal.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 *
 * @llr
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}: @p ja_interrupt_handler()
 *   shall set @p global_thread_stack to @p frame before it handles the vector
 *   of @p frame.
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02}: If and only if the low 2
 *   bits of @p cs of @p frame are not 3 (the frame is not from user mode),
 *   @p ja_interrupt_handler() shall set @p global_thread_stack back to its
 *   value at entry after it has handled the vector.
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_03}: If the vector of @p frame
 *   is @p{EXCEPTION_SYSCALL}, @p ja_interrupt_handler() shall call
 *   @p process_syscall() once with @p frame.
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_04}: If the vector of @p frame
 *   is @p{EXCEPTION_TIMER}, @p ja_interrupt_handler() shall call
 *   @p ja_bsp_process_timer() once with @p frame.
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_05}: If the vector of @p frame
 *   is neither @p{EXCEPTION_SYSCALL} nor @p{EXCEPTION_TIMER} and is from
 *   @p{IRQ_VECTOR_FIRST} to @p{IRQ_VECTOR_LAST}, @p ja_interrupt_handler()
 *   shall call none of @p process_syscall(), @p ja_bsp_process_timer(),
 *   @p ja_gdb_trap() and @p process_exception().
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06}: If the vector of @p frame
 *   is @p{EXCEPTION_DEBUG} or @p{EXCEPTION_BREAKPOINT} and @p ja_gdb_trap()
 *   returns true for @p frame, the vector and whether the frame is from user
 *   mode, @p ja_interrupt_handler() shall call neither @p raise_signal() nor
 *   @p process_exception().
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07}: If the vector of @p frame
 *   is @p{EXCEPTION_DEBUG} or @p{EXCEPTION_BREAKPOINT} and @p ja_gdb_trap()
 *   returns false for @p frame, the vector and whether the frame is from user
 *   mode, and the frame is not from user mode or @p raise_signal() returns
 *   false, @p ja_interrupt_handler() shall call @p process_exception() once
 *   with @p frame and whether the frame is from user mode.
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08}: If the vector of @p frame
 *   is none of @p{EXCEPTION_SYSCALL}, @p{EXCEPTION_TIMER}, @p{EXCEPTION_DEBUG}
 *   and @p{EXCEPTION_BREAKPOINT}, and is not from @p{IRQ_VECTOR_FIRST} to
 *   @p{IRQ_VECTOR_LAST}, and the frame is not from user mode or
 *   @p raise_signal() returns false, @p ja_interrupt_handler() shall call
 *   @p process_exception() once with @p frame and whether the frame is from
 *   user mode, without calling @p ja_gdb_trap().
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_09}: If and only if the low 2
 *   bits of @p cs of @p frame are 3 (the frame is from user mode),
 *   @p ja_interrupt_handler() shall, after it has handled the vector, call
 *   @p jet_signal_check() with @p frame, @p ja_tss_set_rsp0() with the address
 *   that follows the frame (@p{frame + 1}) and then
 *   @p pok_partition_return_user_fp().
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02,
 *     HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_03}
 * - @llrid{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}: If @p frame is from user
 *   mode, its vector is that of an exception that @p ja_gdb_trap() has not
 *   handled, and @p raise_signal() returns true for it,
 *   @p ja_interrupt_handler() shall not call @p process_exception().
 *   @traced_from{HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01,
 *     HLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_04}
 *
 * @design
 * 1. Set @p from_user to @p{(frame->cs & 3U) == 3U}.
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_09},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 * 2. Set @p vector to @p{frame->vector}.
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_03},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_04},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_05},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08}
 * 3. Set @p previous_frame to @p global_thread_stack.
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02}
 * 4. Set @p global_thread_stack to @p frame.
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_01}
 * 5. If @p vector is equal to @p{EXCEPTION_SYSCALL}:
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_03}
 *    1. Call @p process_syscall() with the argument @p frame.
 * 6. Otherwise, if @p vector is equal to @p{EXCEPTION_TIMER}:
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_04}
 *    1. Call @p ja_bsp_process_timer() with the argument @p frame.
 * 7. Otherwise, if @p vector is greater than or equal to @p{IRQ_VECTOR_FIRST}
 *    and @p vector is less than or equal to @p{IRQ_VECTOR_LAST}:
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_05}
 * 8. Otherwise: @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08},
 *    @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 *    1. Set @p handled to @p{FALSE}.
 *    2. If @p vector is equal to @p{EXCEPTION_DEBUG} or @p vector is equal to
 *       @p{EXCEPTION_BREAKPOINT}:
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07}
 *       1. Call @p ja_gdb_trap() with the arguments @p frame,
 *          @p{(uint32_t)vector} and @p from_user, and store the result in
 *          @p handled.
 *    3. If @p handled is false and @p from_user is true:
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 *       1. Set @p handled to @p{raise_signal(frame)}.
 *          @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *          @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08},
 *          @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 *    4. If @p handled is false:
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_06},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08},
 *       @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_10}
 *       1. Call @p process_exception() with the arguments @p frame and
 *          @p from_user. @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_07},
 *          @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_08}
 * 9. If @p from_user is false: @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_02}
 *    1. Set @p global_thread_stack to @p previous_frame.
 * 10. If @p from_user is true: @llrref{LLRQ_INTERRUPT_JA_INTERRUPT_HANDLER_09}
 *     1. Call @p jet_signal_check() with the argument @p frame.
 *     2. Call @p ja_tss_set_rsp0() with the argument @p{(uint64_t)(frame + 1)}.
 *     3. Call @p pok_partition_return_user_fp().
 *
 * @calls
 * - process_syscall()
 * - ja_bsp_process_timer()
 * - ja_gdb_trap()
 * - raise_signal()
 * - process_exception()
 * - jet_signal_check()
 * - ja_tss_set_rsp0()
 * - pok_partition_return_user_fp()
 */
void ja_interrupt_handler(interrupt_frame* frame)
{
   pok_bool_t from_user = (frame->cs & 3U) == 3U;
   uint64_t vector = frame->vector;

#ifdef POK_NEEDS_GDB
   // Registers of the interrupted thread, for the GDB server.
   interrupt_frame* previous_frame = global_thread_stack;
   global_thread_stack = frame;
#endif /* POK_NEEDS_GDB */

   if (vector == EXCEPTION_SYSCALL)
   {
      process_syscall(frame);
   }
   else if (vector == EXCEPTION_TIMER)
   {
      ja_bsp_process_timer(frame);
   }
   else if ((vector >= IRQ_VECTOR_FIRST) && (vector <= IRQ_VECTOR_LAST))
   {
      // Other IRQs are masked; this may be a spurious IRQ7/IRQ15 from the PIC.
   }
   else
   {
      pok_bool_t handled = FALSE;

#ifdef POK_NEEDS_GDB
      if ((vector == EXCEPTION_DEBUG) || (vector == EXCEPTION_BREAKPOINT))
      {
         handled = ja_gdb_trap(frame, (uint32_t)vector, from_user);
      }
#endif /* POK_NEEDS_GDB */

      if (!handled && from_user)
      {
         handled = raise_signal(frame);
      }

      if (!handled)
      {
         process_exception(frame, from_user);
      }
   }

#ifdef POK_NEEDS_GDB
   if (!from_user)
   {
      // Back in the kernel code which was interrupted, and to its frame.
      global_thread_stack = previous_frame;
   }
#endif /* POK_NEEDS_GDB */

   if (from_user)
   {
      // Perhaps in the function of the library that handles signals.
      jet_signal_check(frame);

      /*
       * Returning to user space, possibly in another thread than the one
       * which was interrupted: the next interrupt from user space should
       * use the kernel stack of that thread, which ends where its frame
       * ends. FP registers are switched lazily, on return to user space.
       */
      ja_tss_set_rsp0((uint64_t)(frame + 1));
      pok_partition_return_user_fp();
   }
}
