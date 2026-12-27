/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/entry.S to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/entry.S (the CPU support packages are in kernel/csps);
 * the control register, EFER and Multiboot definitions that the hypervisor
 * uses too are in include/csps/x86_64/cpu/regs.h and
 * include/common/multiboot.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of gdt.h,
 * arch/stack.h, <cpu/regs.h> and <common/multiboot.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines and the multiboot
 * header have a type and a size. The macros of the stack are in <asp/stack.h>,
 * the same for arm64.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: _core_entry() clears the direction
 * flag, on which memcpy(), memmove() and memset() depend now.
 */

/*
 * The entry of the kernel on x86_64, in assembly (AT&T syntax).
 *
 * QEMU's Multiboot loader starts the kernel in 32-bit protected mode with
 * paging off. It can't load ELF64 images, so the Multiboot header gives
 * the load addresses (the "a.out kludge") and QEMU loads the file as a
 * flat image: kernel.lds keeps the whole kernel in a single segment that
 * starts at the beginning of the file. _core_entry switches to 64-bit
 * (long) mode with the first GiB identity-mapped, and long_mode_entry
 * calls the kernel.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Entry of the kernel on x86_64.
 */

#include "gdt.h"
#include <asp/stack.h>
/* Shared with the hypervisor. */
#include <cpu/regs.h>
#include <common/multiboot.h>

#ifndef __DOXYGEN__
/*
 * The Multiboot header: the magic number, the flags, their checksum, and
 * the addresses at which the loader loads the image and enters it.
 */
.section .multiboot, "a"
  .align MULTIBOOT_HEADER_ALIGN
  .type multiboot_header, @object
multiboot_header:
  .long   MULTIBOOT_MAGIC
  .long   MULTIBOOT_LOAD_ADDRS
  .long   -(MULTIBOOT_MAGIC + MULTIBOOT_LOAD_ADDRS)
  .long   multiboot_header      /* header_addr */
  .long   __pok_load_begin      /* load_addr */
  .long   __pok_load_end        /* load_end_addr */
  .long   __pok_end             /* bss_end_addr */
  .long   _core_entry           /* entry_addr */
  .size multiboot_header, . - multiboot_header

.section .text
#endif

/**
 * @funcname _core_entry
 *
 * @description
 * The entry of the kernel, where the Multiboot loader starts it in 32-bit
 * protected mode with paging off: masks interrupts, clears the direction flag
 * (Multiboot leaves it undefined, and C code expects it clear), sets the boot
 * stack, enables PAE and global pages, loads the boot page tables (the first
 * GiB identity-mapped with large pages), enables long mode and no-execute
 * pages, enables paging with write protection, which activates long mode,
 * loads ja_gdt and goes on at @p long_mode_entry() in 64-bit mode.
 *
 * @globals
 * @table
 * @row{boot_stack, char[JA_BOOT_STACK_SIZE], The boot stack}
 * @row{boot_pml4, uint64_t[BOOT_PT_ENTRIES], The top-level boot page table}
 * @row{boot_gdt_desc, uint16_t + uint32_t, The operand of lgdt: the
 *   limit and the address of ja_gdt}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_X86_64__CORE_ENTRY_01}: When the Multiboot loader
 *   enters it, @p{_core_entry()} shall go on at @p long_mode_entry() in
 *   64-bit mode, with the kernel code segment, interrupts masked, the
 *   direction flag clear, the first GiB of memory identity-mapped, PAE,
 *   global pages, no-execute pages and write protection enabled, and the
 *   stack pointer at the top of the boot stack.
 *   @traced_from{SRQ_JET_BOOT_001, SRQ_JET_BOOT_002}
 *   @traces_to{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}: @p{_core_entry()} shall clear
 *   the interrupt and direction flags, set esp to boot_stack plus
 *   @p{JA_BOOT_STACK_SIZE}, set @p{CR4_PAE} and @p{CR4_PGE} in cr4, write the
 *   address of boot_pml4 to cr3, set @p{EFER_LME} and @p{EFER_NXE} in the MSR
 *   @p{MSR_EFER}, set @p{CR0_PG}, @p{CR0_WP} and @p{CR0_PE} in cr0, load the
 *   GDT with boot_gdt_desc and jump to @p long_mode_entry() with the selector
 *   @p{GDT_KERNEL_CODE}.
 *   @traced_from{HLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *
 * @design
 * 1. Clear the interrupt flag (@p{cli}).
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 * 2. Clear the direction flag (@p{cld}).
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 * 3. Set @p esp to the address of boot_stack plus
 *    @p{JA_BOOT_STACK_SIZE}, the top of the boot stack.
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 * 4. Enable PAE and global pages:
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *    1. Read @p cr4 into @p{eax}.
 *    2. Set @p{CR4_PAE} and @p{CR4_PGE} in @p{eax}.
 *    3. Write @p eax to @p{cr4}.
 * 5. Load the boot page tables:
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *    1. Set @p eax to the address of boot_pml4.
 *    2. Write @p eax to @p{cr3}.
 * 6. Enable long mode and no-execute pages:
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *    1. Set @p ecx to @p{MSR_EFER}.
 *    2. Read the MSR (@p{rdmsr}) into @p edx and @p{eax}.
 *    3. Set @p{EFER_LME} and @p{EFER_NXE} in @p{eax}.
 *    4. Write @p edx and @p eax to the MSR (@p{wrmsr}).
 * 7. Enable paging, which activates long mode (in compatibility mode):
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *    1. Read @p cr0 into @p{eax}.
 *    2. Set @p{CR0_PG}, @p{CR0_WP} and @p{CR0_PE} in @p{eax}.
 *    3. Write @p eax to @p{cr0}.
 * 8. Load the GDT with boot_gdt_desc (@p{lgdt}).
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 * 9. Jump to @p long_mode_entry() with the selector @p{GDT_KERNEL_CODE}
 *    (@p{ljmp}), which enters 64-bit mode.
 *    @llrref{LLRQ_ENTRY_X86_64__CORE_ENTRY_01}
 *
 * @calls
 * - long_mode_entry()
 */
#ifdef __DOXYGEN__
void _core_entry(void);
#else
.code32
.globl _core_entry
.type _core_entry, @function
_core_entry:
  cli
  cld
  movl $(boot_stack + JA_BOOT_STACK_SIZE), %esp

  movl %cr4, %eax
  orl $(CR4_PAE | CR4_PGE), %eax
  movl %eax, %cr4
  movl $boot_pml4, %eax
  movl %eax, %cr3

  movl $MSR_EFER, %ecx
  rdmsr
  orl $(EFER_LME | EFER_NXE), %eax
  wrmsr

  movl %cr0, %eax
  orl $(CR0_PG | CR0_WP | CR0_PE), %eax
  movl %eax, %cr0

  lgdt boot_gdt_desc
  ljmp $GDT_KERNEL_CODE, $long_mode_entry
.size _core_entry, . - _core_entry
#endif

/**
 * @funcname long_mode_entry
 *
 * @description
 * The first 64-bit code of the kernel: loads the kernel data segment into
 * ds, es and ss and the null selector into fs and gs, sets the boot stack
 * again with the 64-bit stack pointer and a null frame pointer, lets the
 * partitions use SSE (the kernel itself never uses its registers,
 * -mgeneral-regs-only), and calls pok_arch_init() and jet_boot(). jet_boot()
 * doesn't return; if it did, the processor would halt forever.
 *
 * @globals
 * @table
 * @row{boot_stack, char[JA_BOOT_STACK_SIZE], The boot stack}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_LONG_MODE_ENTRY_01}: When it is entered,
 *   @p long_mode_entry() shall call pok_arch_init() and then jet_boot(),
 *   with ds, es and ss the kernel data segment, fs and gs the null
 *   selector, the stack pointer at the top of the boot stack, rbp 0, and
 *   SSE enabled.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_THR_013}
 *   @traces_to{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 * - @hlrid{HLRQ_ENTRY_LONG_MODE_ENTRY_02}: If jet_boot() returns,
 *   @p long_mode_entry() shall halt the processor and never return.
 *   @traced_from{SRQ_JET_BOOT_007}
 *   @traces_to{LLRQ_ENTRY_LONG_MODE_ENTRY_02}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_LONG_MODE_ENTRY_01}: @p long_mode_entry()
 *   shall load @p{GDT_KERNEL_DATA} into ds, es and ss and 0 into fs and gs,
 *   set rsp to boot_stack plus @p{JA_BOOT_STACK_SIZE} and rbp to 0, clear
 *   @p{CR0_EM} and set @p{CR0_MP} in cr0, set @p{CR4_OSFXSR} and
 *   @p{CR4_OSXMMEXCPT} in cr4, and call pok_arch_init() and then
 *   jet_boot(), once each.
 *   @traced_from{HLRQ_ENTRY_LONG_MODE_ENTRY_01}
 * - @llrid{LLRQ_ENTRY_LONG_MODE_ENTRY_02}: After jet_boot() returns,
 *   @p long_mode_entry() shall execute @p hlt in an endless loop.
 *   @traced_from{HLRQ_ENTRY_LONG_MODE_ENTRY_02}
 *
 * @design
 * 1. Load the data segments:
 *    @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 *    1. Set @p ax to @p{GDT_KERNEL_DATA}.
 *    2. Set @p{ds}, @p es and @p ss to @p{ax}.
 *    3. Set @p ax to 0.
 *    4. Set @p fs and @p gs to @p{ax}.
 * 2. Set @p rsp to the address of boot_stack plus
 *    @p{JA_BOOT_STACK_SIZE}. @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 * 3. Set @p rbp to 0, which ends the frame chain.
 *    @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 * 4. Enable SSE for the partitions:
 *    @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 *    1. Read @p cr0 into @p{rax}.
 *    2. Clear @p{CR0_EM} in @p{rax}.
 *    3. Set @p{CR0_MP} in @p{rax}.
 *    4. Write @p rax to @p{cr0}.
 *    5. Read @p cr4 into @p{rax}.
 *    6. Set @p{CR4_OSFXSR} and @p{CR4_OSXMMEXCPT} in @p{rax}.
 *    7. Write @p rax to @p{cr4}.
 * 5. Call pok_arch_init(). @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 * 6. Call jet_boot(). @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_01}
 * 7. Repeat forever: @llrref{LLRQ_ENTRY_LONG_MODE_ENTRY_02}
 *    1. Execute @p{hlt}.
 *
 * @calls
 * - pok_arch_init()
 * - jet_boot()
 */
#ifdef __DOXYGEN__
static void long_mode_entry(void);
#else
.code64
.type long_mode_entry, @function
long_mode_entry:
  movw $GDT_KERNEL_DATA, %ax
  movw %ax, %ds
  movw %ax, %es
  movw %ax, %ss
  xorw %ax, %ax
  movw %ax, %fs
  movw %ax, %gs

  movq $(boot_stack + JA_BOOT_STACK_SIZE), %rsp
  xorq %rbp, %rbp

  movq %cr0, %rax
  andq $~CR0_EM, %rax
  orq $CR0_MP, %rax
  movq %rax, %cr0
  movq %cr4, %rax
  orq $(CR4_OSFXSR | CR4_OSXMMEXCPT), %rax
  movq %rax, %cr4

  call pok_arch_init
  call jet_boot
loop:
  hlt
  jmp loop
.size long_mode_entry, . - long_mode_entry
#endif

/**
 * @funcname pok_trap
 *
 * @description
 * Stops the kernel at a breakpoint, for the GDB server: executes int3,
 * whose exception the GDB server takes as a stop at the address of this
 * routine (pok_trap_addr()), and returns when the debugger resumes.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_X86_64_POK_TRAP_01}: @p pok_trap() shall raise a
 *   breakpoint exception at its own address and return when the exception
 *   handler returns.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_ENTRY_X86_64_POK_TRAP_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_X86_64_POK_TRAP_01}: @p pok_trap() shall execute
 *   int3 once and return.
 *   @traced_from{HLRQ_ENTRY_X86_64_POK_TRAP_01}
 *
 * @design
 * 1. Execute @p{int3}. @llrref{LLRQ_ENTRY_X86_64_POK_TRAP_01}
 * 2. Return. @llrref{LLRQ_ENTRY_X86_64_POK_TRAP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void pok_trap(void);
#else
  .globl pok_trap
  .type pok_trap, @function
pok_trap:
  int3
  ret
  .size pok_trap, . - pok_trap

.section .data

/*
 * The only GDT, with a descriptor for each selector of gdt.h; the TSS
 * descriptor, 16 bytes, is filled by gdt.c.
 */
  .align JA_GDT_ALIGN
  .globl ja_gdt
ja_gdt:
  .quad 0                       /* null */
  .quad GDT_DESC_CODE64         /* GDT_KERNEL_CODE */
  .quad GDT_DESC_DATA           /* GDT_KERNEL_DATA */
  .quad JA_GDT_DESC_USER_DATA
  .quad JA_GDT_DESC_USER_CODE
  .quad 0, 0                    /* GDT_TSS */
ja_gdt_end:

/* The operand of lgdt: the limit (the size minus 1) and the address. */
  .align JA_GDT_ALIGN
boot_gdt_desc:
  .word ja_gdt_end - ja_gdt - 1
  .long ja_gdt

/*
 * The boot page tables: the first GiB is identity-mapped with large pages,
 * one entry in each of the top two levels.
 */
  .align BOOT_PT_SIZE
boot_pml4:
  .quad boot_pdpt + (BOOT_PTE_PRESENT | BOOT_PTE_WRITABLE)
  .fill BOOT_PT_ENTRIES - 1, BOOT_PT_ENTRY_SIZE, 0
boot_pdpt:
  .quad boot_pd + (BOOT_PTE_PRESENT | BOOT_PTE_WRITABLE)
  .fill BOOT_PT_ENTRIES - 1, BOOT_PT_ENTRY_SIZE, 0
boot_pd:
  .set addr, 0
  .rept BOOT_PT_ENTRIES
  .quad addr + (BOOT_PTE_PRESENT | BOOT_PTE_WRITABLE | BOOT_PTE_LARGE)
  .set addr, addr + LARGE_PAGE_SIZE
  .endr

/* The boot stack. */
.section .bss
  .align JA_STACK_ALIGN
boot_stack:
  .space JA_BOOT_STACK_SIZE
#endif
