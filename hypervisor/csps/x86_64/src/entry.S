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
 * Modified by Kirill Brazhnikov, 2026-11-08: moved from hypervisor/src/ to
 * arch/x86_64/.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/entry.S (the code of the processor architecture is in
 * hypervisor/csps); the definitions that the kernel uses too are in
 * include/csps/x86_64/cpu/regs.h and include/common/multiboot.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of
 * <arch/internal.h>, <cpu/regs.h> and <common/multiboot.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines and the data in the
 * code have a type and a size. The size of the stack is HV_CPU_STACK_SIZE and
 * the alignment of a word HV_WORD_SIZE, the names of both architectures
 * (<hv/hv.h>).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The entry of the hypervisor on x86_64 and the start-up code of the other
 * CPUs, in assembly (AT&T syntax).
 *
 * Boot CPU: QEMU's Multiboot loader (-kernel) jumps to hv_entry32 in 32-bit
 * protected mode with paging off and EBX holding the address of the
 * Multiboot information. QEMU loads ELF64 files only by the Multiboot
 * header's load addresses (the "a.out kludge"), so hv.lds makes the image a
 * single segment that starts at the beginning of the file. The code clears
 * the BSS, builds page tables that map the first 4 GiB to themselves with
 * large pages (from 3 GiB on uncached, for the local APIC and other MMIO),
 * switches to long mode and calls hv_main(mbi).
 *
 * Other CPUs (APs): smp.c copies hv_ap_trampoline to AP_TRAMPOLINE and sends
 * them a start-up IPI with its page number. They begin in real mode there,
 * switch to protected mode and to long mode with the boot CPU's page
 * tables, and call hv_ap_main(hv_ap_cpu_index) on the stack hv_ap_stack_top,
 * both set by smp.c for each AP in turn.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Entry of the hypervisor on x86_64.
 */

/* Shared with the kernel. */
#include <cpu/regs.h>
#include <common/multiboot.h>
#include <arch/internal.h>

#ifndef __DOXYGEN__
/* Loads the data segment into ds, es and ss, and 0 into fs and gs. */
.macro LOAD_DATA_SEGMENTS
  movw $GDT_DATA, %ax
  movw %ax, %ds
  movw %ax, %es
  movw %ax, %ss
  xorl %eax, %eax
  movw %ax, %fs
  movw %ax, %gs
.endm

/*
 * The Multiboot header: the magic number, the flags, their checksum, and
 * the addresses at which the loader loads the image and enters it.
 */
  .section .multiboot, "a"
  .balign MULTIBOOT_HEADER_ALIGN
  .type multiboot_header, @object
multiboot_header:
  .long MULTIBOOT_MAGIC
  .long MULTIBOOT_LOAD_ADDRS
  .long -(MULTIBOOT_MAGIC + MULTIBOOT_LOAD_ADDRS)
  .long multiboot_header        // header address
  .long __hv_load_begin         // start of the loaded part
  .long __hv_load_end           // end of the loaded part
  .long __hv_end                // end of the BSS
  .long hv_entry32              // entry point
  .size multiboot_header, . - multiboot_header

  .text
#endif

/**
 * @funcname hv_entry32
 *
 * @description
 * The entry of the hypervisor on the boot CPU, where the Multiboot loader
 * starts it in 32-bit protected mode with paging off: masks interrupts,
 * stores the address of the Multiboot information (in ebx) at
 * multiboot_info, clears the BSS, sets the boot stack, builds the page
 * tables (@p build_page_tables()), enters long mode
 * (@p enter_long_mode()) and goes on at @p boot_entry64() in 64-bit mode.
 *
 * @globals
 * @table
 * @row{multiboot_info, uint32_t, The address of the Multiboot information}
 * @row{boot_stack, char[HV_CPU_STACK_SIZE], The boot stack}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HV_ENTRY32_01}: When the Multiboot loader
 *   enters it, @p hv_entry32() shall store the address of the Multiboot
 *   information at multiboot_info, clear the BSS, and go on at
 *   @p boot_entry64() in 64-bit mode, with interrupts masked, the first
 *   4 GiB identity-mapped, and the stack pointer at the top of the boot
 *   stack.
 *   @traced_from{SRQ_HV_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_HV_ENTRY32_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HV_ENTRY32_01}: @p hv_entry32() shall clear
 *   the interrupt and direction flags, store ebx at multiboot_info, store
 *   0 in each byte from __hv_load_end to __hv_end, set esp to boot_stack
 *   plus @p{HV_CPU_STACK_SIZE}, call @p build_page_tables() and
 *   @p enter_long_mode(), once each, and jump to @p boot_entry64() with
 *   the selector @p{GDT_CODE64}.
 *   @traced_from{HLRQ_ENTRY_HV_ENTRY32_01}
 *
 * @design
 * 1. Clear the interrupt flag (@p{cli}).
 *    @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 * 2. Clear the direction flag (@p{cld}).
 *    @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 * 3. Store @p ebx at multiboot_info (in .data, not cleared below).
 *    @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 * 4. Clear the BSS: @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 *    1. Set @p edi to the address of @p{__hv_load_end}.
 *    2. Set @p ecx to the address of @p{__hv_end}.
 *    3. Subtract @p edi from @p{ecx}.
 *    4. Set @p eax to 0.
 *    5. Store @p al in @p ecx bytes from @p{edi} (@p{rep stosb}).
 * 5. Set @p esp to the address of boot_stack plus
 *    @p{HV_CPU_STACK_SIZE}. @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 * 6. Call @p build_page_tables(). @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 * 7. Call @p enter_long_mode(). @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 * 8. Jump to @p boot_entry64() with the selector @p{GDT_CODE64}
 *    (@p{ljmp}). @llrref{LLRQ_ENTRY_HV_ENTRY32_01}
 *
 * @calls
 * - build_page_tables()
 * - enter_long_mode()
 * - boot_entry64()
 */
#ifdef __DOXYGEN__
void hv_entry32(void);
#else
  .code32
  .globl hv_entry32
  .type hv_entry32, @function
hv_entry32:
  cli
  cld
  movl %ebx, multiboot_info

  movl $__hv_load_end, %edi
  movl $__hv_end, %ecx
  subl %edi, %ecx
  xorl %eax, %eax
  rep stosb

  movl $(boot_stack + HV_CPU_STACK_SIZE), %esp
  call build_page_tables
  call enter_long_mode
  ljmp $GDT_CODE64, $boot_entry64
  .size hv_entry32, . - hv_entry32
#endif

/**
 * @funcname build_page_tables
 *
 * @description
 * Fills the boot page tables, which the BSS clearing left 0: the first
 * entry of pml4 points to pdpt, the first @p{HV_BOOT_PD_TABLES} entries of
 * pdpt to the page directories, and the page directories map the first
 * 4 GiB to themselves with large pages, writable, uncached from
 * @p{HV_UNCACHED_FROM} on.
 *
 * @globals
 * @table
 * @row{pml4, uint64_t[BOOT_PT_ENTRIES], The top-level page table}
 * @row{pdpt, uint64_t[BOOT_PT_ENTRIES], The page directory pointer table}
 * @row{page_directories, uint64_t[HV_BOOT_PD_ENTRIES], The page
 *   directories, one after the other}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_BUILD_PAGE_TABLES_01}:
 *   @p build_page_tables() shall fill the boot page tables so that they
 *   map the first 4 GiB of the physical memory to themselves, writable,
 *   with pages of 2 MiB, cached below 3 GiB and uncached from 3 GiB on.
 *   @traced_from{SRQ_HV_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_BUILD_PAGE_TABLES_01,
 *     LLRQ_ENTRY_BUILD_PAGE_TABLES_02,
 *     LLRQ_ENTRY_BUILD_PAGE_TABLES_03,
 *     LLRQ_ENTRY_BUILD_PAGE_TABLES_04}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_BUILD_PAGE_TABLES_01}: @p build_page_tables()
 *   shall store the address of pdpt with @p{BOOT_PTE_PRESENT} and
 *   @p{BOOT_PTE_WRITABLE} in the low 32 bits of the first entry of pml4.
 *   @traced_from{HLRQ_ENTRY_BUILD_PAGE_TABLES_01}
 * - @llrid{LLRQ_ENTRY_BUILD_PAGE_TABLES_02}: For each n from 0 to
 *   @p{HV_BOOT_PD_TABLES} minus 1, @p build_page_tables() shall store the
 *   address of page_directories plus n times @p{BOOT_PT_SIZE}, with
 *   @p{BOOT_PTE_PRESENT} and @p{BOOT_PTE_WRITABLE}, in the low 32 bits of
 *   entry n of pdpt.
 *   @traced_from{HLRQ_ENTRY_BUILD_PAGE_TABLES_01}
 * - @llrid{LLRQ_ENTRY_BUILD_PAGE_TABLES_03}: For each n from 0 to
 *   @p{HV_BOOT_PD_ENTRIES} minus 1 whose address n times
 *   @p{LARGE_PAGE_SIZE} is less than @p{HV_UNCACHED_FROM},
 *   @p build_page_tables() shall store that address with
 *   @p{BOOT_PTE_PRESENT}, @p{BOOT_PTE_WRITABLE} and @p{BOOT_PTE_LARGE} in
 *   the low 32 bits of entry n of page_directories.
 *   @traced_from{HLRQ_ENTRY_BUILD_PAGE_TABLES_01}
 * - @llrid{LLRQ_ENTRY_BUILD_PAGE_TABLES_04}: For each n from 0 to
 *   @p{HV_BOOT_PD_ENTRIES} minus 1 whose address n times
 *   @p{LARGE_PAGE_SIZE} is not less than @p{HV_UNCACHED_FROM},
 *   @p build_page_tables() shall store that address with
 *   @p{BOOT_PTE_PRESENT}, @p{BOOT_PTE_WRITABLE}, @p{BOOT_PTE_LARGE},
 *   @p{BOOT_PTE_PWT} and @p{BOOT_PTE_PCD} in the low 32 bits of entry n of
 *   page_directories.
 *   @traced_from{HLRQ_ENTRY_BUILD_PAGE_TABLES_01}
 *
 * @design
 * 1. Store the address of pdpt plus @p{BOOT_PTE_PRESENT} and
 *    @p{BOOT_PTE_WRITABLE} at pml4.
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_01}
 * 2. Set @p eax to the address of page_directories.
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_02}
 * 3. Set @p ecx to 0. @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_02}
 * 4. Repeat the following while @p ecx is less than
 *    @p{HV_BOOT_PD_TABLES} (at least once):
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_02}
 *    1. Set @p edx to @p eax plus @p{BOOT_PTE_PRESENT} and
 *       @p{BOOT_PTE_WRITABLE}.
 *    2. Store @p edx at pdpt plus @p ecx times @p{BOOT_PT_ENTRY_SIZE}.
 *    3. Add @p{BOOT_PT_SIZE} to @p{eax}.
 *    4. Increment @p{ecx}.
 * 5. Set @p eax to 0, the physical address of the first page.
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_03},
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_04}
 * 6. Set @p ecx to 0, the index over all the page directories.
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_03},
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_04}
 * 7. Repeat the following while @p ecx is less than
 *    @p{HV_BOOT_PD_ENTRIES} (at least once):
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_03},
 *    @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_04}
 *    1. Set @p edx to @p eax with @p{BOOT_PTE_PRESENT},
 *       @p{BOOT_PTE_WRITABLE} and @p{BOOT_PTE_LARGE} set.
 *    2. If @p eax is not less than @p{HV_UNCACHED_FROM}:
 *       @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_04}
 *       1. Set @p{BOOT_PTE_PWT} and @p{BOOT_PTE_PCD} in @p{edx}.
 *    3. Store @p edx at page_directories plus @p ecx times
 *       @p{BOOT_PT_ENTRY_SIZE}.
 *    4. Add @p{LARGE_PAGE_SIZE} to @p{eax}.
 *    5. Increment @p{ecx}.
 * 8. Return. @llrref{LLRQ_ENTRY_BUILD_PAGE_TABLES_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void build_page_tables(void);
#else
  .type build_page_tables, @function
build_page_tables:
  movl $(pdpt + (BOOT_PTE_PRESENT | BOOT_PTE_WRITABLE)), pml4

  movl $page_directories, %eax
  xorl %ecx, %ecx
1:
  leal (BOOT_PTE_PRESENT | BOOT_PTE_WRITABLE)(%eax), %edx
  movl %edx, pdpt(, %ecx, BOOT_PT_ENTRY_SIZE)
  addl $BOOT_PT_SIZE, %eax
  incl %ecx
  cmpl $HV_BOOT_PD_TABLES, %ecx
  jb 1b

  xorl %eax, %eax
  xorl %ecx, %ecx
2:
  movl %eax, %edx
  orl $(BOOT_PTE_PRESENT | BOOT_PTE_WRITABLE | BOOT_PTE_LARGE), %edx
  cmpl $HV_UNCACHED_FROM, %eax
  jb 3f
  orl $(BOOT_PTE_PWT | BOOT_PTE_PCD), %edx
3:
  movl %edx, page_directories(, %ecx, BOOT_PT_ENTRY_SIZE)
  addl $LARGE_PAGE_SIZE, %eax
  incl %ecx
  cmpl $HV_BOOT_PD_ENTRIES, %ecx
  jb 2b
  ret
  .size build_page_tables, . - build_page_tables
#endif

/**
 * @funcname enter_long_mode
 *
 * @description
 * Switches a CPU in protected mode to long mode with the boot page tables
 * (any CPU): enables PAE and global pages, loads pml4, enables long mode
 * and no-execute pages, enables paging with write protection, and loads
 * the GDT. It returns in compatibility mode: the caller jumps to 64-bit
 * code.
 *
 * @globals
 * @table
 * @row{pml4, uint64_t[BOOT_PT_ENTRIES], The top-level page table}
 * @row{gdt_descriptor, uint16_t + uint32_t, The operand of lgdt: the limit
 *   and the address of gdt}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_ENTER_LONG_MODE_01}: When it is called in
 *   protected mode, @p enter_long_mode() shall return in long mode
 *   (compatibility mode), with the boot page tables, PAE, global pages,
 *   no-execute pages and write protection enabled and the GDT of the
 *   hypervisor loaded.
 *   @traced_from{SRQ_HV_BOOT_001, SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_ENTER_LONG_MODE_01}: @p enter_long_mode()
 *   shall set @p{CR4_PAE} and @p{CR4_PGE} in cr4, write the address of
 *   pml4 to cr3, set @p{EFER_LME} and @p{EFER_NXE} in the MSR
 *   @p{MSR_EFER}, set @p{CR0_PE}, @p{CR0_WP} and @p{CR0_PG} in cr0, load
 *   the GDT with gdt_descriptor and return.
 *   @traced_from{HLRQ_ENTRY_ENTER_LONG_MODE_01}
 *
 * @design
 * 1. Enable PAE and global pages:
 *    @llrref{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 *    1. Read @p cr4 into @p{eax}.
 *    2. Set @p{CR4_PAE} and @p{CR4_PGE} in @p{eax}.
 *    3. Write @p eax to @p{cr4}.
 * 2. Load the page tables: @llrref{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 *    1. Set @p eax to the address of pml4.
 *    2. Write @p eax to @p{cr3}.
 * 3. Enable long mode and no-execute pages:
 *    @llrref{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 *    1. Set @p ecx to @p{MSR_EFER}.
 *    2. Read the MSR (@p{rdmsr}) into @p edx and @p{eax}.
 *    3. Set @p{EFER_LME} and @p{EFER_NXE} in @p{eax}.
 *    4. Write @p edx and @p eax to the MSR (@p{wrmsr}).
 * 4. Enable paging, which activates long mode:
 *    @llrref{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 *    1. Read @p cr0 into @p{eax}.
 *    2. Set @p{CR0_PE}, @p{CR0_WP} and @p{CR0_PG} in @p{eax}.
 *    3. Write @p eax to @p{cr0}.
 * 5. Load the GDT with gdt_descriptor (@p{lgdt}).
 *    @llrref{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 * 6. Return. @llrref{LLRQ_ENTRY_ENTER_LONG_MODE_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void enter_long_mode(void);
#else
  .type enter_long_mode, @function
enter_long_mode:
  movl %cr4, %eax
  orl $(CR4_PAE | CR4_PGE), %eax
  movl %eax, %cr4
  movl $pml4, %eax
  movl %eax, %cr3

  movl $MSR_EFER, %ecx
  rdmsr
  orl $(EFER_LME | EFER_NXE), %eax
  wrmsr

  movl %cr0, %eax
  orl $(CR0_PE | CR0_WP | CR0_PG), %eax
  movl %eax, %cr0

  lgdt gdt_descriptor
  ret
  .size enter_long_mode, . - enter_long_mode
#endif

/**
 * @funcname boot_entry64
 *
 * @description
 * The first 64-bit code of the boot CPU: loads the data segments
 * (LOAD_DATA_SEGMENTS), sets the boot stack again with the 64-bit stack
 * pointer and a null frame pointer, and calls hv_main() with the address
 * of the Multiboot information. hv_main() doesn't return; if it did, the
 * CPU would halt (@p halt()).
 *
 * @globals
 * @table
 * @row{multiboot_info, uint32_t, The address of the Multiboot information}
 * @row{boot_stack, char[HV_CPU_STACK_SIZE], The boot stack}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_BOOT_ENTRY64_01}: When it is entered in
 *   64-bit mode, @p boot_entry64() shall call hv_main() with the address of
 *   the Multiboot information, with ds, es and ss the data segment, fs and
 *   gs 0, the stack pointer at the top of the boot stack and rbp 0.
 *   @traced_from{SRQ_HV_BOOT_001, SRQ_HV_BOOT_005}
 *   @traces_to{LLRQ_ENTRY_BOOT_ENTRY64_01}
 * - @hlrid{HLRQ_ENTRY_BOOT_ENTRY64_02}: If hv_main() returns,
 *   @p boot_entry64() shall halt the CPU with its interrupts masked.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_ENTRY_BOOT_ENTRY64_02}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_BOOT_ENTRY64_01}: @p boot_entry64() shall
 *   load @p{GDT_DATA} into ds, es and ss and 0 into fs and gs, set rsp to
 *   boot_stack plus @p{HV_CPU_STACK_SIZE} and ebp to 0, and call hv_main()
 *   once with edi set to the value of multiboot_info.
 *   @traced_from{HLRQ_ENTRY_BOOT_ENTRY64_01}
 * - @llrid{LLRQ_ENTRY_BOOT_ENTRY64_02}: After hv_main() returns,
 *   @p boot_entry64() shall jump to @p halt().
 *   @traced_from{HLRQ_ENTRY_BOOT_ENTRY64_02}
 *
 * @design
 * 1. Load the data segments (LOAD_DATA_SEGMENTS):
 *    @llrref{LLRQ_ENTRY_BOOT_ENTRY64_01}
 *    1. Set @p ax to @p{GDT_DATA}.
 *    2. Set @p{ds}, @p es and @p ss to @p{ax}.
 *    3. Set @p eax to 0.
 *    4. Set @p fs and @p gs to @p{ax}.
 * 2. Set @p rsp to the address of boot_stack plus
 *    @p{HV_CPU_STACK_SIZE}. @llrref{LLRQ_ENTRY_BOOT_ENTRY64_01}
 * 3. Set @p ebp to 0, which ends the frame chain.
 *    @llrref{LLRQ_ENTRY_BOOT_ENTRY64_01}
 * 4. Set @p edi to the value of multiboot_info.
 *    @llrref{LLRQ_ENTRY_BOOT_ENTRY64_01}
 * 5. Call hv_main(). @llrref{LLRQ_ENTRY_BOOT_ENTRY64_01}
 * 6. Jump to @p halt(). @llrref{LLRQ_ENTRY_BOOT_ENTRY64_02}
 *
 * @calls
 * - hv_main()
 * - halt()
 */
#ifdef __DOXYGEN__
static void boot_entry64(void);
#else
  .code64
  .type boot_entry64, @function
boot_entry64:
  LOAD_DATA_SEGMENTS
  movq $(boot_stack + HV_CPU_STACK_SIZE), %rsp
  xorl %ebp, %ebp
  movl multiboot_info(%rip), %edi
  call hv_main
  jmp halt
  .size boot_entry64, . - boot_entry64
#endif

/**
 * @funcname ap_entry64
 *
 * @description
 * The first 64-bit code of another CPU: loads the data segments
 * (LOAD_DATA_SEGMENTS), sets the stack that smp.c chose for it
 * (hv_ap_stack_top) with a null frame pointer, and calls hv_ap_main() with
 * its index in the CPU table (hv_ap_cpu_index). hv_ap_main() doesn't
 * return; if it did, the CPU would go on at @p halt(), which follows.
 *
 * @globals
 * @table
 * @row{hv_ap_stack_top, uint64_t, The top of the stack of the CPU}
 * @row{hv_ap_cpu_index, uint32_t, The index of the CPU in the CPU table}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_AP_ENTRY64_01}: When it is entered in 64-bit
 *   mode, @p ap_entry64() shall call hv_ap_main() with the value of
 *   hv_ap_cpu_index, with ds, es and ss the data segment, fs and gs 0, the
 *   stack pointer at hv_ap_stack_top and rbp 0.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ENTRY_AP_ENTRY64_01}
 * - @hlrid{HLRQ_ENTRY_AP_ENTRY64_02}: If hv_ap_main() returns,
 *   @p ap_entry64() shall halt the CPU with its interrupts masked.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_ENTRY_AP_ENTRY64_02}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_AP_ENTRY64_01}: @p ap_entry64() shall load
 *   @p{GDT_DATA} into ds, es and ss and 0 into fs and gs, set rsp to the
 *   value of hv_ap_stack_top and ebp to 0, and call hv_ap_main() once with
 *   edi set to the value of hv_ap_cpu_index.
 *   @traced_from{HLRQ_ENTRY_AP_ENTRY64_01}
 * - @llrid{LLRQ_ENTRY_AP_ENTRY64_02}: After hv_ap_main() returns,
 *   @p ap_entry64() shall go on at @p halt().
 *   @traced_from{HLRQ_ENTRY_AP_ENTRY64_02}
 *
 * @design
 * 1. Load the data segments (LOAD_DATA_SEGMENTS, as in
 *    @p boot_entry64()). @llrref{LLRQ_ENTRY_AP_ENTRY64_01}
 * 2. Set @p rsp to the value of hv_ap_stack_top.
 *    @llrref{LLRQ_ENTRY_AP_ENTRY64_01}
 * 3. Set @p ebp to 0. @llrref{LLRQ_ENTRY_AP_ENTRY64_01}
 * 4. Set @p edi to the value of hv_ap_cpu_index.
 *    @llrref{LLRQ_ENTRY_AP_ENTRY64_01}
 * 5. Call hv_ap_main(). @llrref{LLRQ_ENTRY_AP_ENTRY64_01}
 * 6. Go on at @p halt(), which follows.
 *    @llrref{LLRQ_ENTRY_AP_ENTRY64_02}
 *
 * @calls
 * - hv_ap_main()
 * - halt()
 */
#ifdef __DOXYGEN__
static void ap_entry64(void);
#else
  .type ap_entry64, @function
ap_entry64:
  LOAD_DATA_SEGMENTS
  movq hv_ap_stack_top(%rip), %rsp
  xorl %ebp, %ebp
  movl hv_ap_cpu_index(%rip), %edi
  call hv_ap_main
  .size ap_entry64, . - ap_entry64
#endif

/**
 * @funcname halt
 *
 * @description
 * Halts the CPU for good: masks its interrupts and halts, again after any
 * non-maskable interrupt.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HALT_01}: When it is entered, @p halt() shall
 *   halt the CPU with its interrupts masked and never return.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_ENTRY_HALT_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HALT_01}: @p halt() shall execute cli and hlt
 *   in an endless loop.
 *   @traced_from{HLRQ_ENTRY_HALT_01}
 *
 * @design
 * 1. Repeat forever: @llrref{LLRQ_ENTRY_HALT_01}
 *    1. Clear the interrupt flag (@p{cli}).
 *    2. Execute @p{hlt}.
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void halt(void);
#else
  .type halt, @function
halt:
  cli
  hlt
  jmp halt
  .size halt, . - halt
#endif

/**
 * @funcname hv_ap_trampoline
 *
 * @description
 * The start of another CPU, which smp.c copies to @p{AP_TRAMPOLINE} with
 * the rest of the trampoline, up to hv_ap_trampoline_end, and where the
 * start-up IPI starts the CPU in real mode: masks interrupts, loads the
 * GDT (with the null segment as ds), enables protected mode and goes on at
 * @p ap_protected_mode() in 32-bit mode. It refers to its own labels by
 * their addresses in the copy (@p{HV_AP_ADDR()}).
 *
 * @globals
 * @table
 * @row{ap_gdt_descriptor, uint16_t + uint32_t, The operand of lgdt in the
 *   trampoline: the limit and the address of gdt}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HV_AP_TRAMPOLINE_01}: When a start-up IPI
 *   starts a CPU at its copy, @p hv_ap_trampoline() shall go on at the copy
 *   of @p ap_protected_mode() in 32-bit protected mode, with interrupts
 *   masked and the GDT of the hypervisor loaded.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}: @p hv_ap_trampoline()
 *   shall clear the interrupt and direction flags, set ds to 0, load the
 *   GDT with the copy of ap_gdt_descriptor, set @p{CR0_PE} in cr0, and
 *   jump to the copy of @p ap_protected_mode() with the selector
 *   @p{GDT_CODE32}.
 *   @traced_from{HLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 *
 * @design
 * 1. Clear the interrupt flag (@p{cli}).
 *    @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 * 2. Clear the direction flag (@p{cld}).
 *    @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 * 3. Set @p ax to 0. @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 * 4. Set @p ds to @p{ax}. @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 * 5. Load the GDT with @p{HV_AP_ADDR(ap_gdt_descriptor)} (@p{lgdtl}).
 *    @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 * 6. Enable protected mode: @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 *    1. Read @p cr0 into @p{eax}.
 *    2. Set @p{CR0_PE} in @p{eax}.
 *    3. Write @p eax to @p{cr0}.
 * 7. Jump to @p{HV_AP_ADDR(ap_protected_mode)} with the selector
 *    @p{GDT_CODE32} (@p{ljmpl}).
 *    @llrref{LLRQ_ENTRY_HV_AP_TRAMPOLINE_01}
 *
 * @calls
 * - ap_protected_mode()
 */
#ifdef __DOXYGEN__
void hv_ap_trampoline(void);
#else
  .code16
  .globl hv_ap_trampoline
  .type hv_ap_trampoline, @function
hv_ap_trampoline:
  cli
  cld
  xorw %ax, %ax
  movw %ax, %ds
  lgdtl HV_AP_ADDR(ap_gdt_descriptor)
  movl %cr0, %eax
  orl $CR0_PE, %eax
  movl %eax, %cr0
  ljmpl $GDT_CODE32, $HV_AP_ADDR(ap_protected_mode)
  .size hv_ap_trampoline, . - hv_ap_trampoline
#endif

/**
 * @funcname ap_protected_mode
 *
 * @description
 * The 32-bit part of the start of another CPU, in the copy of the
 * trampoline: loads the data segment into ds, es and ss, sets the small
 * stack of the trampoline, calls @p enter_long_mode() at its address in the
 * image (absolute, because the copy runs elsewhere), and goes on at
 * @p ap_entry64() in 64-bit mode.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_AP_PROTECTED_MODE_01}: When it is entered in
 *   32-bit protected mode, @p ap_protected_mode() shall go on at
 *   @p ap_entry64() in 64-bit mode, with the boot page tables and the GDT
 *   of the hypervisor.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_AP_PROTECTED_MODE_01}:
 *   @p ap_protected_mode() shall load @p{GDT_DATA} into ds, es and ss, set
 *   esp to the copy of ap_stack_top, call @p enter_long_mode() once at its
 *   address in the image, and jump to @p ap_entry64() with the selector
 *   @p{GDT_CODE64}.
 *   @traced_from{HLRQ_ENTRY_AP_PROTECTED_MODE_01}
 *
 * @design
 * 1. Set @p ax to @p{GDT_DATA}.
 *    @llrref{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 * 2. Set @p{ds}, @p es and @p ss to @p{ax}.
 *    @llrref{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 * 3. Set @p esp to @p{HV_AP_ADDR(ap_stack_top)}.
 *    @llrref{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 * 4. Set @p eax to the address of @p enter_long_mode() in the image.
 *    @llrref{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 * 5. Call the function at the address in @p{eax}.
 *    @llrref{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 * 6. Jump to @p ap_entry64() with the selector @p{GDT_CODE64}
 *    (@p{ljmp}). @llrref{LLRQ_ENTRY_AP_PROTECTED_MODE_01}
 *
 * @calls
 * - enter_long_mode()
 * - ap_entry64()
 */
#ifdef __DOXYGEN__
static void ap_protected_mode(void);
#else
  .code32
  .type ap_protected_mode, @function
ap_protected_mode:
  movw $GDT_DATA, %ax
  movw %ax, %ds
  movw %ax, %es
  movw %ax, %ss
  movl $HV_AP_ADDR(ap_stack_top), %esp
  movl $enter_long_mode, %eax
  call *%eax
  ljmp $GDT_CODE64, $ap_entry64
  .size ap_protected_mode, . - ap_protected_mode

/* The operand of lgdt in the trampoline: the limit and the address. */
  .balign HV_GDT_ALIGN
  .type ap_gdt_descriptor, @object
ap_gdt_descriptor:
  .word gdt_end - gdt - 1
  .long gdt
  .size ap_gdt_descriptor, . - ap_gdt_descriptor

/* The stack of the trampoline, for the call of enter_long_mode. */
  .balign HV_STACK_ALIGN
  .type ap_stack, @object
ap_stack:
  .space HV_AP_STACK_SIZE
  .size ap_stack, . - ap_stack
ap_stack_top:
  .globl hv_ap_trampoline_end
hv_ap_trampoline_end:

  .data

/* The address of the Multiboot information (hv_entry32). */
multiboot_info:
  .long 0

/* The stack and the index of the next CPU to start (smp.c). */
  .balign HV_WORD_SIZE
  .globl hv_ap_stack_top
hv_ap_stack_top:
  .quad 0
  .globl hv_ap_cpu_index
hv_ap_cpu_index:
  .long 0

/* The GDT: the null descriptor, then one for each selector. */
  .balign HV_GDT_ALIGN
gdt:
  .quad 0                       // null descriptor
  .quad GDT_DESC_CODE64         // GDT_CODE64
  .quad GDT_DESC_DATA           // GDT_DATA
  .quad HV_GDT_DESC_CODE32      // GDT_CODE32
gdt_end:

/* The operand of lgdt: the limit (the size minus 1) and the address. */
  .balign HV_GDT_ALIGN
gdt_descriptor:
  .word gdt_end - gdt - 1
  .long gdt

  .bss

/* The boot page tables (build_page_tables). */
  .balign BOOT_PT_SIZE
pml4:
  .space BOOT_PT_SIZE
pdpt:
  .space BOOT_PT_SIZE
page_directories:
  .space BOOT_PT_SIZE * HV_BOOT_PD_TABLES

/* The boot stack. */
  .balign HV_STACK_ALIGN
boot_stack:
  .space HV_CPU_STACK_SIZE
#endif
