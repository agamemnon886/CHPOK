/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * kernel/arch/x86/space.c to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void; internal linkage for file-local
 * definitions; writing CR3 is a small inline-assembly function; the
 * initial FPU control words are stored byte by byte instead of through
 * cast pointers; the number of spaces is unsigned; deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: memory_blocks_init()
 * doesn't modify its parameter; operands of mixed precedence are parenthesized;
 * deviations are documented where a guideline can't be followed. Long lines are
 * wrapped at 80 columns. ja_ustack_alloc() compares the user's stack size with
 * the free space before aligning it, so that the sum can't wrap around.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: struct jet_fp_store is moved
 * to space.h, so that the GDB server can read and write it.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: ja_x86_64_space_t, jet_fp_store_t,
 * jet_kernel_shared_t, jet_space_layout_t, mb_config_rights_t, memory_block_t;
 * the macros and the declaration of ja_x86_64_user_jump() are moved to
 * kernel/arch/x86_64/space.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * mb_config_rights_e (was mb_config_rights_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/space.c (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs. A memory block at a bad virtual address
 * stops the kernel (it was left unmapped), as on arm64 and as SRQ_JET_BOOT_005
 * requires.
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
 * Modified by Kirill Brazhnikov, 2026-12-06: ja_space_layout_get(),
 * ja_space_shared_data(), ja_space_get_heap(), ja_ustack_init(),
 * ja_ustack_alloc(), ja_alloc_fp_store(), pok_virt_to_phys() and
 * pok_phys_to_virt(), the same on arm64, are moved to
 * kernel/csps/common/space.c; ja_x86_64_space_t is renamed ja_space_t.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator; the C17
 * spelling __asm__ of the keyword asm.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: map_user_page() maps the memory of
 * a device without caching it, and memory_blocks_init() takes the place of a
 * block from ja_memory_block_place(). ja_space_t is in <asp/deployment.h>, the
 * same type on both architectures, with the member table_base (it was cr3).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/x86_64/space.c; the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: ja_space_switch() also switches
 * the I/O ports that user mode may use.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a memory block may have a second
 * view, which can only be read (pid_to_view). The volumes get their RAM.
 */

/**
 * @file
 * User spaces on x86_64.
 *
 * Every space has its own page tables (4-level paging, 4K pages). They
 * contain:
 *  - identity mapping of RAM with 2 MiB pages, accessible only from the
 *    kernel (global, shared by all spaces);
 *  - for user spaces, partition's memory mapped at
 *    POK_PARTITION_MEMORY_BASE, accessible from user space.
 *
 * Space 0 (kernel) has only the identity mapping.
 *
 * Memory blocks are mapped into the spaces which have access to them,
 * read-only or read-write: blocks of RAM, allocated after partitions' memory
 * (as on arm64, their configured PhysicalAddress is not used), and the memory
 * of devices, at its configured PhysicalAddress and not cached.
 *
 * The file also has the space switches and the FP registers (the layout,
 * heap and user stacks of the spaces, the same on arm64, are in
 * jetos/csps/common/src/space.c).
 */

#include <types.h>
#include <errno.h>
#include <libc.h>
#include <assert.h>

#include <asp/arch.h>
#include <asp/alloc.h>
#include <asp/space.h>
#include <asp/deployment.h>
#include <core/debug.h>
#include <core/memblocks_config.h>

#include "gdt.h"
#include "space.h"
#include <asp/memory.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated.
 */

/* Page directory with the kernel's identity mapping of RAM. */
static uint64_t* kernel_pd;
/* Top-level table of the kernel (space 0). */
static uint64_t kernel_cr3;

/**
 * @funcname cpu_write_cr3
 *
 * @description
 * Writes CR3: switches to a top-level page table.
 *
 * @params
 * @table
 * @row{cr3, uint64_t, [in] The physical address of the table.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_CPU_WRITE_CR3_01}: @p cpu_write_cr3() shall switch the
 *   processor to a top-level page table.
 *   @traced_from{SRQ_JET_MEM_002}
 *   @traces_to{LLRQ_SPACE_CPU_WRITE_CR3_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_CPU_WRITE_CR3_01}: @p cpu_write_cr3() shall write @p cr3
 *   to CR3.
 *   @traced_from{HLRQ_SPACE_CPU_WRITE_CR3_01}
 *
 * @design
 * 1. Execute the assembly code @p{mov %0, %%%cr3}.
 *    @llrref{LLRQ_SPACE_CPU_WRITE_CR3_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): page table
 * entries hold physical addresses, which are converted to pointers to walk
 * and fill the tables (the kernel maps physical memory one-to-one), and the
 * memory of partitions and memory blocks is described by physical addresses.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (cpu_write_cr3(), ja_fp_save() and
 * ja_fp_restore()): privileged
 * instructions are written as GNU inline assembly, each isolated in a small
 * function.
 */
static void cpu_write_cr3(uint64_t cr3)
{
    __asm__ volatile ("mov %0, %%cr3" : : "r" (cr3) : "memory");
}

/**
 * @funcname table_alloc
 *
 * @description
 * Allocates a zeroed page table from the kernel heap.
 *
 * @return The table.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{table, uint64_t *, The table}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_TABLE_ALLOC_01}: @p table_alloc() shall give a
 *   page table of zeros from the kernel heap.
 *   @traced_from{SRQ_JET_MEM_002, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_SPACE_X86_64_TABLE_ALLOC_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_TABLE_ALLOC_01}: @p table_alloc() shall call
 *   @p ja_mem_alloc_aligned() once with @p{PAGE_SIZE} and @p{PAGE_SIZE}, set
 *   the @p{PAGE_SIZE} bytes that it gives to 0 with @p memset(), and return
 *   their address.
 *   @traced_from{HLRQ_SPACE_X86_64_TABLE_ALLOC_01}
 *
 * @design
 * 1. Call @p ja_mem_alloc_aligned() with the arguments @p{PAGE_SIZE} and
 *    @p{PAGE_SIZE}, and store the result in @p table.
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_ALLOC_01}
 * 2. Call @p memset() with the arguments @p table, @p 0 and @p{PAGE_SIZE}.
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_ALLOC_01}
 * 3. Return @p table. @llrref{LLRQ_SPACE_X86_64_TABLE_ALLOC_01}
 *
 * @calls
 * - ja_mem_alloc_aligned()
 * - memset()
 */
static uint64_t* table_alloc(void)
{
    uint64_t* table = ja_mem_alloc_aligned(PAGE_SIZE, PAGE_SIZE);
    (void) memset(table, 0, PAGE_SIZE);
    return table;
}

/**
 * @funcname pml4_create
 *
 * @description
 * Allocates a top-level page table with the kernel's identity mapping of RAM.
 *
 * @return The table.
 *
 * @globals
 * @table
 * @row{kernel_pd, uint64_t *, The page directory of the kernel's identity
 *   mapping of RAM}
 * @endtable
 *
 * @locals
 * @table
 * @row{pdpt, uint64_t *, Its page directory pointer table}
 * @row{pml4, uint64_t *, The top-level table}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_PML4_CREATE_01}: @p pml4_create() shall create a
 *   top-level page table that maps the RAM for the kernel only, at the same
 *   addresses.
 *   @traced_from{SRQ_JET_MEM_002, SRQ_JET_MEM_003}
 *   @traces_to{LLRQ_SPACE_PML4_CREATE_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_PML4_CREATE_01}: @p pml4_create() shall call
 *   @p table_alloc() twice, set entry 0 of the first table to the address of
 *   the second one with @p{PTE_TABLE_USER}, set entry 0 of the second table to
 *   the address of @p kernel_pd with @p{PTE_TABLE_KERNEL}, and return the first
 *   table.
 *   @traced_from{HLRQ_SPACE_PML4_CREATE_01}
 *
 * @design
 * 1. Call @p table_alloc(), and store the result in @p pml4.
 *    @llrref{LLRQ_SPACE_PML4_CREATE_01}
 * 2. Call @p table_alloc(), and store the result in @p pdpt.
 *    @llrref{LLRQ_SPACE_PML4_CREATE_01}
 * 3. Set @p{pml4[0]} to @p{(uint64_t)pdpt | PTE_TABLE_USER}.
 *    @llrref{LLRQ_SPACE_PML4_CREATE_01}
 * 4. Set @p{pdpt[0]} to @p{(uint64_t)kernel_pd | PTE_TABLE_KERNEL}.
 *    @llrref{LLRQ_SPACE_PML4_CREATE_01}
 * 5. Return @p pml4. @llrref{LLRQ_SPACE_PML4_CREATE_01}
 *
 * @calls
 * - table_alloc()
 */
static uint64_t* pml4_create(void)
{
    uint64_t* pml4 = table_alloc();
    uint64_t* pdpt = table_alloc();

    pml4[0] = (uint64_t)pdpt | PTE_TABLE_USER;
    pdpt[0] = (uint64_t)kernel_pd | PTE_TABLE_KERNEL;

    return pml4;
}

/**
 * @funcname table_next
 *
 * @description
 * Returns the next-level page table that an entry points to, creating it if
 * needed; an entry of the kernel's mapping is fatal.
 *
 * @params
 * @table
 * @row{entry, uint64_t *, [in,out] The entry.}
 * @endtable
 *
 * @return The next-level table.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_TABLE_NEXT_01}: If an entry of a user mapping is
 *   empty or points to a next-level table of the user mapping, @p table_next()
 *   shall give that table, creating it for an empty entry.
 *   @traced_from{SRQ_JET_MEM_001, SRQ_JET_MEM_003}
 *   @traces_to{LLRQ_SPACE_X86_64_TABLE_NEXT_01,
 *     LLRQ_SPACE_X86_64_TABLE_NEXT_03}
 * - @hlrid{HLRQ_SPACE_X86_64_TABLE_NEXT_02}: If an entry of a user mapping
 *   belongs to the kernel's mapping, @p table_next() shall stop the kernel with
 *   the message @p{User mapping overlaps with the kernel's one}.
 *   @traced_from{SRQ_JET_MEM_001, SRQ_JET_MEM_003}
 *   @traces_to{LLRQ_SPACE_X86_64_TABLE_NEXT_02}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_TABLE_NEXT_01}: If the entry at @p entry is 0,
 *   @p table_next() shall set it to the result of @p table_alloc() with
 *   @p{PTE_TABLE_USER}, and return the address of that table.
 *   @traced_from{HLRQ_SPACE_X86_64_TABLE_NEXT_01}
 * - @llrid{LLRQ_SPACE_X86_64_TABLE_NEXT_02}: If the entry at @p entry is not 0
 *   and @p{PTE_US} is not set in it, @p table_next() shall call @p pok_fatal()
 *   with @p{"User mapping overlaps with the kernel's one"}.
 *   @traced_from{HLRQ_SPACE_X86_64_TABLE_NEXT_02}
 * - @llrid{LLRQ_SPACE_X86_64_TABLE_NEXT_03}: If the entry at @p entry is not 0
 *   and @p{PTE_US} is set in it, @p table_next() shall return the address in
 *   the entry (its bits @p{PTE_ADDR_MASK}), without calling @p table_alloc().
 *   @traced_from{HLRQ_SPACE_X86_64_TABLE_NEXT_01}
 *
 * @design
 * 1. If the value at @p entry is equal to @p{0U}:
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_NEXT_01}
 *    1. Set @p{*entry} to @p{(uint64_t)table_alloc() | PTE_TABLE_USER}.
 * 2. Otherwise, if @p{(*entry & PTE_US)} is equal to @p{0U}:
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_NEXT_02},
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_NEXT_03}
 *    1. Call @p pok_fatal() with the argument
 *       @p{"User mapping overlaps with the kernel's one"}.
 *       @llrref{LLRQ_SPACE_X86_64_TABLE_NEXT_02}
 * 3. Return @p{(uint64_t*)(*entry & PTE_ADDR_MASK)}.
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_NEXT_01},
 *    @llrref{LLRQ_SPACE_X86_64_TABLE_NEXT_03}
 *
 * @calls
 * - table_alloc()
 * - pok_fatal()
 */
static uint64_t* table_next(uint64_t* entry)
{
    if (*entry == 0U) {
        *entry = (uint64_t)table_alloc() | PTE_TABLE_USER;
    } else if ((*entry & PTE_US) == 0U) {
        pok_fatal("User mapping overlaps with the kernel's one");
    } else {
        // The entry already points to a table.
    }

    return (uint64_t*)(*entry & PTE_ADDR_MASK);
}

/**
 * @funcname map_user_page
 *
 * @description
 * Maps a user page at a virtual address to a physical address, in the RAM or in
 * the memory of a device.
 *
 * @params
 * @table
 * @row{pml4, uint64_t *, [in,out] The top-level table of the space.}
 * @row{va, uint64_t, [in] The virtual address.}
 * @row{pa, uint64_t, [in] The physical address.}
 * @row{writable, pok_bool_t, [in] Whether it may be written.}
 * @row{exec, pok_bool_t, [in] Whether it may be executed.}
 * @row{device, pok_bool_t, [in] Whether it is the memory of a device.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pd, uint64_t *, The page directory}
 * @row{pdpt, uint64_t *, The page directory pointer table}
 * @row{pt, uint64_t *, The page table}
 * @row{pte, uint64_t, The page table entry of the page}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_MAP_USER_PAGE_01}: @p map_user_page() shall map a
 *   user page at a virtual address to a physical page, writable or not,
 *   executable or not.
 *   @traced_from{SRQ_JET_MEM_001, SRQ_JET_MEM_004}
 *   @traces_to{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01,
 *     LLRQ_SPACE_X86_64_MAP_USER_PAGE_02, LLRQ_SPACE_X86_64_MAP_USER_PAGE_03}
 * - @hlrid{HLRQ_SPACE_X86_64_MAP_USER_PAGE_02}: For a page of the memory of a
 *   device, @p map_user_page() shall map it as memory that the processor
 *   neither caches nor reorders accesses to.
 *   @traced_from{SRQ_JET_MEM_022}
 *   @traces_to{LLRQ_SPACE_X86_64_MAP_USER_PAGE_04}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01}: @p map_user_page() shall call
 *   @p table_next() with the address of the entry
 *   @p{TABLE_INDEX(va, PML4_SHIFT)} of @p pml4, then with the entry
 *   @p{TABLE_INDEX(va, PDPT_SHIFT)} of the table that it returns, then with the
 *   entry @p{TABLE_INDEX(va, PD_SHIFT)} of the next table, and set the entry
 *   @p{TABLE_INDEX(va, PT_SHIFT)} of the last table to @p pa with @p{PTE_P} and
 *   @p{PTE_US}.
 *   @traced_from{HLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * - @llrid{LLRQ_SPACE_X86_64_MAP_USER_PAGE_02}: If and only if @p writable is
 *   true, @p map_user_page() shall set @p{PTE_RW} in that entry.
 *   @traced_from{HLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * - @llrid{LLRQ_SPACE_X86_64_MAP_USER_PAGE_03}: If and only if @p exec is
 *   false, @p map_user_page() shall set @p{PTE_NX} in that entry.
 *   @traced_from{HLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * - @llrid{LLRQ_SPACE_X86_64_MAP_USER_PAGE_04}: If and only if @p device is
 *   true, @p map_user_page() shall set @p{PTE_DEVICE} in that entry.
 *   @traced_from{HLRQ_SPACE_X86_64_MAP_USER_PAGE_02}
 *
 * @design
 * 1. Call @p table_next() with the address of
 *    @p{pml4[TABLE_INDEX(va, PML4_SHIFT)]}, and store the result in @p pdpt.
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * 2. Call @p table_next() with the address of
 *    @p{pdpt[TABLE_INDEX(va, PDPT_SHIFT)]}, and store the result in @p pd.
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * 3. Call @p table_next() with the address of
 *    @p{pd[TABLE_INDEX(va, PD_SHIFT)]}, and store the result in @p pt.
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * 4. Set @p pte to @p{pa | PTE_P | PTE_US}.
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01}
 * 5. If @p writable is true: @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_02}
 *    1. Set the bits @p{PTE_RW} in @p pte.
 * 6. If @p exec is false: @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_03}
 *    1. Set the bits @p{PTE_NX} in @p pte.
 * 7. If @p device is true: @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_04}
 *    1. Set the bits @p{PTE_DEVICE} in @p pte.
 * 8. Set @p{pt[TABLE_INDEX(va, PT_SHIFT)]} to @p pte.
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_01},
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_02},
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_03},
 *    @llrref{LLRQ_SPACE_X86_64_MAP_USER_PAGE_04}
 *
 * @calls
 * - table_next()
 */
static void map_user_page(uint64_t* pml4, uint64_t va, uint64_t pa,
    pok_bool_t writable, pok_bool_t exec, pok_bool_t device)
{
    uint64_t* pdpt = table_next(&pml4[TABLE_INDEX(va, PML4_SHIFT)]);
    uint64_t* pd = table_next(&pdpt[TABLE_INDEX(va, PDPT_SHIFT)]);
    uint64_t* pt = table_next(&pd[TABLE_INDEX(va, PD_SHIFT)]);
    uint64_t pte = pa | PTE_P | PTE_US;

    if (writable) {
        pte |= PTE_RW;
    }
    if (!exec) {
        pte |= PTE_NX;
    }
    if (device) {
        pte |= PTE_DEVICE;
    }
    pt[TABLE_INDEX(va, PT_SHIFT)] = pte;
}

/**
 * @funcname memory_blocks_init
 *
 * @description
 * Maps each memory block into the spaces that have access to it (read-only or
 * read-write): RAM after the partitions or the memory of a device; a block at
 * a bad virtual address is fatal, as on arm64.
 *
 * @params
 * @table
 * @row{phys_next, uintptr_t *, [in,out] The next free physical address of the
 *   RAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @row{ja_spaces_n, uint32_t, Their number}
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the
 *   configuration}
 * @row{jet_memory_blocks_n, size_t, Their number}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a block}
 * @row{mblock, memory_block_t *, The block}
 * @row{offset, size_t, The offset of a page in the block}
 * @row{phys, uintptr_t, Its physical address}
 * @row{pml4, uint64_t *, The space's top-level table}
 * @row{rights, mb_config_rights_e, The space's access to the block}
 * @row{size, size_t, Its size, rounded up to pages}
 * @row{space_id, uint32_t, A space}
 * @row{virt, uint64_t, Its virtual address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01}: @p memory_blocks_init()
 *   shall map each memory block, which is RAM after the partitions or the
 *   memory of a device, at its virtual address into each space that may access
 *   it, read-only or read-write, and not executable.
 *   @traced_from{SRQ_JET_MEM_004, SRQ_JET_MEM_014, SRQ_JET_MEM_021}
 *   @traces_to{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02,
 *     LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03,
 *     LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04}
 * - @hlrid{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02}: @p memory_blocks_init()
 *   shall stop the kernel, with a message, for a memory block whose virtual
 *   address is not page aligned or lies in the memory of the partitions.
 *   @traced_from{SRQ_JET_BOOT_005, SRQ_JET_BOOT_008}
 *   @traces_to{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01}
 * - @hlrid{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}: @p memory_blocks_init()
 *   shall map a memory block a second time, 8 GiB behind its virtual address,
 *   read-only and not executable, into each space for which the configuration
 *   has such a view.
 *   @traced_from{SRQ_JET_MEM_031}
 *   @traces_to{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_05,
 *     LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_06}
 * - @hlrid{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04}: @p memory_blocks_init()
 *   shall store the first physical address behind the RAM of the memory blocks
 *   at @p{phys_next}.
 *   @traced_from{SRQ_JET_FILE_032}
 *   @traces_to{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01}: If @p virt_addr of a
 *   memory block (@p{jet_memory_blocks[i]}, for @p i less than
 *   @p jet_memory_blocks_n) is not a multiple of @p{PAGE_SIZE}, or is less than
 *   @p{POK_PARTITION_MEMORY_BASE + POK_PARTITION_MEMORY_MAX_SIZE},
 *   @p memory_blocks_init() shall call @p printf() with @p{"Memory block '%%s'
 *   at 0x%%lx: virtual address should be page-aligned and not below
 *   0x%%llx\n"}, the name of the block, its @p virt_addr and that limit, and
 *   then @p pok_fatal() with @p{"Wrong memory block configuration"}.
 *   @traced_from{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02}
 * - @llrid{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02}: For each block, in their
 *   order, @p memory_blocks_init() shall call @p ja_memory_block_place() once
 *   with the block, its size rounded up to @p{PAGE_SIZE} and @p{phys_next}.
 *   @traced_from{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01,
 *     HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04}
 * - @llrid{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}: For each space @p space_id
 *   from 1 to @p ja_spaces_n and below @p{MAX_PID} whose right of the block
 *   (@p{pid_to_rights[space_id]}) is not @p{MB_CONFIG_NO_ACCESS},
 *   @p memory_blocks_init() shall call @p map_user_page(), for each page of the
 *   block, with the top table of the space (@p table_base of
 *   @p{ja_spaces[space_id - 1]}), @p virt_addr plus the offset of the page, the
 *   result of @p ja_memory_block_place() plus the offset, whether the right is
 *   @p{MB_CONFIG_READ_WRITE}, @p{FALSE} and @p is_device of the block.
 *   @traced_from{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01}
 * - @llrid{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04}: For a space whose right of
 *   the block is @p{MB_CONFIG_NO_ACCESS}, @p memory_blocks_init() shall not
 *   call @p map_user_page().
 *   @traced_from{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01}
 * - @llrid{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_05}: If the right of a space is
 *   not @p{MB_CONFIG_NO_ACCESS} and the element @p space_id of @p pid_to_view
 *   of the block is true, @p memory_blocks_init() shall also call
 *   @p map_user_page(), for each page of the block, with the top table of the
 *   space, @p virt_addr plus @p{JET_MEMORY_BLOCK_READ_VIEW} plus the offset of
 *   the page, the result of @p ja_memory_block_place() plus the offset,
 *   @p{FALSE}, @p{FALSE} and @p{FALSE}.
 *   @traced_from{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_06}: If the element @p space_id
 *   of @p pid_to_view of the block is false, @p memory_blocks_init() shall map
 *   the block into the space only once.
 *   @traced_from{HLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *
 * @design
 * 1. Set @p i to @p 0; then while @p i is less than @p jet_memory_blocks_n,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01},
 *    @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02},
 *    @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03},
 *    @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04},
 *    @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_05},
 *    @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_06}
 *    1. Set @p mblock to the address of @p{jet_memory_blocks[i]}.
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *    2. Set @p virt to @p{mblock->virt_addr}.
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *    3. Call @p ALIGN_VAL() with the arguments @p{mblock->size} and
 *       @p{PAGE_SIZE}, and store the result in @p size.
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *    4. If @p{(virt & (PAGE_SIZE - 1U))} is not equal to @p{0U} or @p virt is
 *       less than
 *       @p{(POK_PARTITION_MEMORY_BASE + POK_PARTITION_MEMORY_MAX_SIZE)}:
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_01}
 *       1. Call @p printf() with the arguments
 *          @p{"Memory block '%%s' at 0x%%lx: virtual address should be "}
 *          @p{"page-aligned and not below 0x%%llx\n"}, @p{mblock->name},
 *          @p{(unsigned long)virt} and
 *          @p{POK_PARTITION_MEMORY_BASE + POK_PARTITION_MEMORY_MAX_SIZE}.
 *       2. Call @p pok_fatal() with the argument
 *          @p{"Wrong memory block configuration"}.
 *    5. Call @p ja_memory_block_place() with the arguments @p mblock, @p size
 *       and @p{phys_next}, and store the result in @p phys.
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_02},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *    6. Set @p space_id to @p{1U}; then while @p space_id is less than or equal
 *       to @p ja_spaces_n and @p space_id is less than @p{MAX_PID}, repeat
 *       (after each pass: increment @p space_id):
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_05},
 *       @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_06}
 *       1. Set @p rights to @p{mblock->pid_to_rights[space_id]}.
 *       2. If @p rights is equal to @p{MB_CONFIG_NO_ACCESS}:
 *          @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_04}
 *          1. Go on with the next pass of the loop.
 *       3. Set @p pml4 to @p{(uint64_t*)ja_spaces[space_id - 1U].table_base}.
 *          @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *       4. Set @p offset to @p{0U}; then while @p offset is less than @p size,
 *          repeat (after each pass: add @p{PAGE_SIZE} to @p offset):
 *          @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_03}
 *          1. Call @p map_user_page() with the arguments @p pml4,
 *             @p{virt + offset}, @p{phys + offset},
 *             @p{rights == MB_CONFIG_READ_WRITE}, @p{FALSE} and
 *             @p{mblock->is_device}.
 *       5. If @p{mblock->pid_to_view[space_id]} is true:
 *          @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_05},
 *          @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_06}
 *          1. Set @p offset to @p{0U}; then while @p offset is less than
 *             @p size, repeat (after each pass: add @p{PAGE_SIZE} to
 *             @p offset): @llrref{LLRQ_SPACE_X86_64_MEMORY_BLOCKS_INIT_05}
 *             1. Call @p map_user_page() with the arguments @p pml4,
 *                @p{virt + JET_MEMORY_BLOCK_READ_VIEW + offset},
 *                @p{phys + offset}, @p{FALSE}, @p{FALSE} and @p{FALSE}.
 *
 * @calls
 * - ALIGN_VAL()
 * - printf()
 * - pok_fatal()
 * - ja_memory_block_place()
 * - map_user_page()
 */
static void memory_blocks_init(uintptr_t* phys_next)
{
    for (size_t i = 0; i < jet_memory_blocks_n; i++)
    {
        memory_block_t* mblock = &jet_memory_blocks[i];
        uint64_t virt = mblock->virt_addr;
        size_t size = ALIGN_VAL(mblock->size, PAGE_SIZE);

        if (((virt & (PAGE_SIZE - 1U)) != 0U)
            || (virt
                < (POK_PARTITION_MEMORY_BASE + POK_PARTITION_MEMORY_MAX_SIZE)))
        {
            // A wrong configuration stops the kernel (as on arm64).
            (void) printf(
                "Memory block '%s' at 0x%lx: virtual address should be "
                "page-aligned and not below 0x%llx\n",
                mblock->name, (unsigned long)virt,
                POK_PARTITION_MEMORY_BASE + POK_PARTITION_MEMORY_MAX_SIZE);
            pok_fatal("Wrong memory block configuration");
        }

        uintptr_t phys = ja_memory_block_place(mblock, size, phys_next);

        for (uint32_t space_id = 1U; (space_id <= ja_spaces_n)
             && (space_id < MAX_PID); space_id++)
        {
            mb_config_rights_e rights = mblock->pid_to_rights[space_id];
            if (rights == MB_CONFIG_NO_ACCESS) {
                continue;
            }

            uint64_t* pml4 = (uint64_t*)ja_spaces[space_id - 1U].table_base;
            for (size_t offset = 0U; offset < size; offset += PAGE_SIZE)
            {
                map_user_page(pml4, virt + offset, phys + offset,
                    rights == MB_CONFIG_READ_WRITE, FALSE, mblock->is_device);
            }
            if (mblock->pid_to_view[space_id])
            {
                for (size_t offset = 0U; offset < size; offset += PAGE_SIZE)
                {
                    map_user_page(pml4,
                        virt + JET_MEMORY_BLOCK_READ_VIEW + offset,
                        phys + offset, FALSE, FALSE, FALSE);
                }
            }
        }
    }
}


static jet_space_id current_space_id = 0;

/**
 * @funcname ja_user_space_jump
 *
 * @description
 * Enters user space in a space: sets the kernel stack of interrupts and jumps
 * to the entry (ja_x86_64_user_jump() in cswitch.S).
 *
 * @params
 * @table
 * @row{stack_kernel, jet_stack_t, [in] The kernel stack of the thread.}
 * @row{space_id, jet_space_id, [in] The space (already switched to).}
 * @row{entry_user, void (JET_USER *)(void), [in] The user entry.}
 * @row{stack_user, jet_ustack_t, [in] The user stack.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_JA_USER_SPACE_JUMP_01}: @p ja_user_space_jump()
 *   shall enter user mode in a space at an entry point with a user stack, with
 *   the kernel stack set for the next interrupt.
 *   @traced_from{SRQ_JET_MEM_012, SRQ_JET_THR_013}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_USER_SPACE_JUMP_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_JA_USER_SPACE_JUMP_01}: @p ja_user_space_jump()
 *   shall call @p ja_tss_set_rsp0() once with @p stack_kernel, and then
 *   @p ja_x86_64_user_jump() with @p stack_kernel, @p entry_user and
 *   @p stack_user.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_USER_SPACE_JUMP_01}
 *
 * @design
 * 1. Call @p ja_tss_set_rsp0() with the argument @p stack_kernel.
 *    @llrref{LLRQ_SPACE_X86_64_JA_USER_SPACE_JUMP_01}
 * 2. Call @p ja_x86_64_user_jump() with the arguments @p stack_kernel,
 *    @p entry_user and @p stack_user.
 *    @llrref{LLRQ_SPACE_X86_64_JA_USER_SPACE_JUMP_01}
 *
 * @calls
 * - ja_tss_set_rsp0()
 * - ja_x86_64_user_jump()
 */
void ja_user_space_jump(
    jet_stack_t stack_kernel,
    jet_space_id space_id,
    void (JET_USER * entry_user)(void),
    jet_ustack_t stack_user)
{
   assert((space_id != 0U) && (space_id <= ja_spaces_n));

   ja_tss_set_rsp0 (stack_kernel);

   ja_x86_64_user_jump(stack_kernel, entry_user, stack_user);
}

/**
 * @funcname ja_space_init
 *
 * @description
 * Sets up the memory at boot: the kernel's identity mapping of RAM with large
 * pages, the layout and physical memory of each space (code and data, heap,
 * stacks) with its page tables, the memory blocks, the RAM of the volumes; then
 * switches to the kernel's table.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @row{ja_spaces_n, uint32_t, Their number}
 * @row{kernel_cr3, uint64_t, The top-level table of the kernel (space 0)}
 * @row{kernel_pd, uint64_t *, The page directory of the kernel's identity
 *   mapping of RAM}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a space}
 * @row{offset, size_t, The offset of a page in the space}
 * @row{pa, uint64_t, A physical address of the identity mapping}
 * @row{phys_base_end, uintptr_t, The end of a space at a configured address}
 * @row{phys_start, uintptr_t, The next free physical address}
 * @row{pml4, uint64_t *, The space's top-level table}
 * @row{size_total, size_t, The size of the space so far}
 * @row{space, ja_space_t *, The space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_INIT_01}: @p ja_space_init() shall set up
 *   the memory at boot: the kernel's mapping of the RAM, and for each partition
 *   a space of its own (code and data, heap, stacks) in physical memory that no
 *   other space has, then the memory blocks, and switch to the kernel's page
 *   table.
 *   @traced_from{SRQ_JET_MEM_001, SRQ_JET_MEM_002}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_INIT_01,
 *     LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_INIT_02}: @p ja_space_init() shall map
 *   the memory of a space with user access, and only its code and data as
 *   executable.
 *   @traced_from{SRQ_JET_MEM_003, SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_INIT_08}
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}: @p ja_space_init() shall place
 *   the spaces from the start of the partitions' memory, and stop the kernel if
 *   a space is too large or does not fit into the RAM.
 *   @traced_from{SRQ_JET_BOOT_005, SRQ_JET_BOOT_008, SRQ_JET_BSP_004,
 *     SRQ_JET_BSP_006}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02,
 *     LLRQ_SPACE_X86_64_JA_SPACE_INIT_03, LLRQ_SPACE_X86_64_JA_SPACE_INIT_04,
 *     LLRQ_SPACE_X86_64_JA_SPACE_INIT_05, LLRQ_SPACE_X86_64_JA_SPACE_INIT_06,
 *     LLRQ_SPACE_X86_64_JA_SPACE_INIT_07}
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_INIT_04}: @p ja_space_init() shall give
 *   the volumes RAM behind the partitions and the memory blocks, which it maps
 *   into no space of a partition.
 *   @traced_from{SRQ_JET_FILE_032}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_01}: @p ja_space_init() shall set
 *   @p kernel_pd to the result of @p table_alloc(), set its entry
 *   @p{TABLE_INDEX(pa, PD_SHIFT)} to @p{pa | PTE_P | PTE_RW | PTE_PS | PTE_G}
 *   for each @p pa from 0 below @p{BOARD_RAM_SIZE} in steps of
 *   @p{LARGE_PAGE_SIZE}, and set @p kernel_cr3 to the result of
 *   @p pml4_create().
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_01}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02}: If @p size_heap of a space
 *   (each of the first @p ja_spaces_n elements of @p ja_spaces, in their order)
 *   is greater than 0, @p ja_space_init() shall set its @p heap_end to
 *   @p size_normal rounded up to 16 (@p ALIGN_VAL()) plus @p size_heap.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_03}: If @p size_heap of a space is
 *   0, @p ja_space_init() shall set its @p heap_end to @p size_normal.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_04}: @p ja_space_init() shall set
 *   @p size_total of a space to its @p heap_end rounded up to 16 plus
 *   @p size_stack, rounded up to @p{PAGE_SIZE} (@p ALIGN_VAL()).
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_05}: If @p phys_base of a space is
 *   0, @p ja_space_init() shall set it to the next free physical address
 *   (@p{POK_PARTITION_MEMORY_PHYS_START} at first) rounded up to @p{PAGE_SIZE},
 *   and take @p phys_base plus @p size_total as the next free physical address.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_06}: If @p phys_base of a space is
 *   not 0, @p ja_space_init() shall leave it as it is, and take @p phys_base
 *   plus @p size_total as the next free physical address if and only if it is
 *   greater than the next free physical address.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_07}: If @p size_total of a space is
 *   greater than @p{POK_PARTITION_MEMORY_MAX_SIZE}, or its @p phys_base plus
 *   @p size_total is greater than @p{BOARD_RAM_SIZE}, @p ja_space_init() shall
 *   call @p printf() with
 *   @p{"Not enough memory for space %%u (0x%%zx bytes at 0x%%lx)\n"}, the index
 *   of the space plus 1, its @p size_total and its @p phys_base, and then
 *   @p pok_fatal() with @p{"Not enough memory for partitions"}.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_08}: @p ja_space_init() shall set
 *   @p table_base of a space to the result of @p pml4_create() and call
 *   @p map_user_page() with that table, @p{POK_PARTITION_MEMORY_BASE} plus the
 *   offset, @p phys_base plus the offset, @p{TRUE}, whether the offset is less
 *   than @p size_normal and @p{FALSE}, for each offset from 0 below
 *   @p size_total in steps of @p{PAGE_SIZE}.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_02}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}: After the spaces,
 *   @p ja_space_init() shall call @p memory_blocks_init() with the address of a
 *   variable that holds the next free physical address, @p ja_volumes_place()
 *   with the value that this variable has then, and @p cpu_write_cr3() with
 *   @p{kernel_cr3}, each once and in this order.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_INIT_01,
 *     HLRQ_SPACE_X86_64_JA_SPACE_INIT_04}
 *
 * @design
 * 1. Set @p phys_start to @p{POK_PARTITION_MEMORY_PHYS_START}.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_05},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_06},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}
 * 2. Call @p table_alloc(), and store the result in @p kernel_pd.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_01}
 * 3. Set @p pa to @p 0; then while @p pa is less than @p{BOARD_RAM_SIZE},
 *    repeat (after each pass: add @p{LARGE_PAGE_SIZE} to @p pa):
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_01}
 *    1. Set @p{kernel_pd[TABLE_INDEX(pa, PD_SHIFT)]} to
 *       @p{pa | PTE_P | PTE_RW | PTE_PS | PTE_G}.
 * 4. Set @p kernel_cr3 to @p{(uint64_t)pml4_create()}.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_01}
 * 5. Set @p i to @p{0U}; then while @p i is less than @p ja_spaces_n, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_03},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_04},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_05},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_06},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_07},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_08}
 *    1. Set @p space to the address of @p{ja_spaces[i]}.
 *    2. Set @p size_total to @p{space->size_normal}.
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02},
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 *    3. If @p{space->size_heap} is greater than @p{0U}:
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02},
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 *       1. Set @p size_total to
 *          @p{ALIGN_VAL(size_total, 16) + space->size_heap}.
 *          @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02}
 *    4. Set @p{space->heap_end} to @p size_total.
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_02},
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_03}
 *    5. Set @p size_total to @p{ALIGN_VAL(size_total, 16) + space->size_stack}.
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_04}
 *    6. Call @p ALIGN_VAL() with the arguments @p size_total and @p{PAGE_SIZE},
 *       and store the result in @p{space->size_total}.
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_04}
 *    7. If @p{space->phys_base} is equal to @p{0U}:
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_05}
 *       1. Call @p ALIGN_VAL() with the arguments @p phys_start and
 *          @p{PAGE_SIZE}, and store the result in @p{space->phys_base}.
 *       2. Set @p phys_start to @p{space->phys_base + space->size_total}.
 *    8. Otherwise: @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_06}
 *       1. Set @p phys_base_end to @p{space->phys_base + space->size_total}.
 *       2. If @p phys_start is less than @p{phys_base_end}:
 *          1. Set @p phys_start to @p phys_base_end.
 *    9. If @p{space->size_total} is greater than
 *       @p{POK_PARTITION_MEMORY_MAX_SIZE} or
 *       @p{(space->phys_base + space->size_total)} is greater than
 *       @p{BOARD_RAM_SIZE}: @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_07}
 *       1. Call @p printf() with the arguments
 *          @p{"Not enough memory for space %%u (0x%%zx bytes at 0x%%lx)\n"},
 *          @p{i + 1U}, @p{space->size_total} and
 *          @p{(unsigned long)space->phys_base}.
 *       2. Call @p pok_fatal() with the argument
 *          @p{"Not enough memory for partitions"}.
 *    10. Call @p pml4_create(), and store the result in @p pml4.
 *        @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_08}
 *    11. Set @p offset to @p{0U}; then while @p offset is less than
 *        @p{space->size_total}, repeat (after each pass: add @p{PAGE_SIZE} to
 *        @p offset): @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_08}
 *        1. Call @p map_user_page() with the arguments @p pml4,
 *           @p{POK_PARTITION_MEMORY_BASE + offset},
 *           @p{space->phys_base + offset}, @p{TRUE},
 *           @p{offset < space->size_normal} and @p{FALSE}.
 *    12. Set @p{space->table_base} to @p{(uint64_t)pml4}.
 *        @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_08}
 * 6. Call @p memory_blocks_init() with the address of @p{phys_start}.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}
 * 7. Call @p ja_volumes_place() with the argument @p phys_start.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}
 * 8. Call @p cpu_write_cr3() with the argument @p kernel_cr3.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_INIT_09}
 *
 * @calls
 * - table_alloc()
 * - pml4_create()
 * - ALIGN_VAL()
 * - printf()
 * - pok_fatal()
 * - map_user_page()
 * - memory_blocks_init()
 * - ja_volumes_place()
 * - cpu_write_cr3()
 */
void ja_space_init(void)
{
    uintptr_t phys_start = POK_PARTITION_MEMORY_PHYS_START;

    kernel_pd = table_alloc();
    for (uint64_t pa = 0; pa < BOARD_RAM_SIZE; pa += LARGE_PAGE_SIZE) {
        kernel_pd[TABLE_INDEX(pa, PD_SHIFT)] = pa | PTE_P | PTE_RW | PTE_PS | PTE_G;
    }

    kernel_cr3 = (uint64_t)pml4_create();

    for(uint32_t i = 0U; i < ja_spaces_n; i++)
    {
        ja_space_t* space = &ja_spaces[i];

        /*
         * Code and data segments should be aligned on 4k;
         */
        size_t size_total = space->size_normal;

        if(space->size_heap > 0U)
        {
            /* Heap should be aligned on 16; (why?) */
            size_total = ALIGN_VAL(size_total, 16) + space->size_heap;
        }

        // Store intermediate result.
        space->heap_end = size_total;

        /* Stack should be aligned on 16; (why?) */
        size_total = ALIGN_VAL(size_total, 16) + space->size_stack;

        /* Such a way, next space will have alignment suitable for code and data. */
        space->size_total = ALIGN_VAL(size_total, PAGE_SIZE);

        if(space->phys_base == 0U)
        {
            space->phys_base = ALIGN_VAL(phys_start, PAGE_SIZE);
            phys_start = space->phys_base + space->size_total;
        }
        else
        {
            assert(space->phys_base >= POK_PARTITION_MEMORY_PHYS_START);
            assert((space->phys_base & (PAGE_SIZE - 1U)) == 0U);
            uintptr_t phys_base_end = space->phys_base + space->size_total;
            if(phys_start < phys_base_end) {
                phys_start = phys_base_end;
            }
        }

        if((space->size_total > POK_PARTITION_MEMORY_MAX_SIZE)
            || ((space->phys_base + space->size_total) > BOARD_RAM_SIZE))
        {
            (void) printf(
                "Not enough memory for space %u (0x%zx bytes at 0x%lx)\n",
                i + 1U, space->size_total, (unsigned long)space->phys_base);
            pok_fatal("Not enough memory for partitions");
        }

        uint64_t* pml4 = pml4_create();
        for(size_t offset = 0U; offset < space->size_total; offset += PAGE_SIZE)
        {
            // Only code and data may be executed.
            map_user_page(pml4, POK_PARTITION_MEMORY_BASE + offset,
                space->phys_base + offset, TRUE, offset < space->size_normal,
                FALSE);
        }

        space->table_base = (uint64_t)pml4;
    }

    memory_blocks_init(&phys_start);
    ja_volumes_place(phys_start);

    cpu_write_cr3(kernel_cr3);
}

/**
 * @funcname ja_space_switch
 *
 * @description
 * Switches to a space, if it isn't the current one: to its page tables (0: the
 * kernel's) and to its I/O ports, which user mode may use from then on.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_space_id, jet_space_id, The current space}
 * @row{ja_io_ports, const ja_io_ports_t[], The I/O ports of the partitions}
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @row{kernel_cr3, uint64_t, The top-level table of the kernel (space 0)}
 * @endtable
 *
 * @locals
 * @table
 * @row{cr3, uint64_t, The space's top-level table}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01}: @p ja_space_switch() shall
 *   switch the processor to the page tables of a space, or of the kernel for
 *   space 0, if it is not the current one.
 *   @traced_from{SRQ_JET_MEM_001, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01,
 *     LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02,
 *     LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_03}
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02}: @p ja_space_switch() shall
 *   allow user mode the I/O ports that the configuration gives to the partition
 *   of a space, or none for space 0, and forbid it all others.
 *   @traced_from{SRQ_JET_MEM_026}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01,
 *     LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_04,
 *     LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_05}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01}: If @p space_id is
 *   @p current_space_id, @p ja_space_switch() shall return without calling
 *   @p cpu_write_cr3() or @p ja_tss_set_io_ports().
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01,
 *     HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02}: If @p space_id is not
 *   @p current_space_id and is not 0, @p ja_space_switch() shall call
 *   @p cpu_write_cr3() once with @p table_base of @p{ja_spaces[space_id - 1]}
 *   and set @p current_space_id to @p space_id.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_03}: If @p space_id is not
 *   @p current_space_id and is 0, @p ja_space_switch() shall call
 *   @p cpu_write_cr3() once with @p kernel_cr3 and set @p current_space_id
 *   to 0.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_04}: If @p space_id is not
 *   @p current_space_id and @p current_space_id is not 0,
 *   @p ja_space_switch() shall first call @p ja_tss_set_io_ports() once with
 *   the address of @p{ja_io_ports[current_space_id - 1]} and @p{FALSE}.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02}
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_05}: If @p space_id is not
 *   @p current_space_id and is not 0, @p ja_space_switch() shall then call
 *   @p ja_tss_set_io_ports() once with the address of
 *   @p{ja_io_ports[space_id - 1]} and @p{TRUE}.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02}
 *
 * @design
 * 1. If @p space_id is equal to @p{current_space_id}:
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01}
 *    1. Return.
 * 2. If @p current_space_id is not equal to @p{0U}:
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_04}
 *    1. Call @p ja_tss_set_io_ports() with the arguments the address of
 *       @p{ja_io_ports[current_space_id - 1U]} and @p{FALSE}.
 * 3. If @p space_id is not equal to @p{0U}:
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_05}
 *    1. Set @p cr3 to @p{ja_spaces[space_id - 1U].table_base}.
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02}
 *    2. Call @p ja_tss_set_io_ports() with the arguments the address of
 *       @p{ja_io_ports[space_id - 1U]} and @p{TRUE}.
 *       @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_05}
 * 4. Otherwise: @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_03}
 *    1. Set @p cr3 to @p kernel_cr3.
 * 5. Call @p cpu_write_cr3() with the argument @p cr3.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_03}
 * 6. Set @p current_space_id to @p space_id.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_02},
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_SWITCH_03}
 *
 * @calls
 * - ja_tss_set_io_ports()
 * - cpu_write_cr3()
 */
void ja_space_switch (jet_space_id space_id)
{
    if(space_id == current_space_id) {
        return;
    }

    uint64_t cr3;

    // Only the partition that runs can use its I/O ports.
    if (current_space_id != 0U) {
        ja_tss_set_io_ports(&ja_io_ports[current_space_id - 1U], FALSE);
    }
    if (space_id != 0U) {
        cr3 = ja_spaces[space_id - 1U].table_base;
        ja_tss_set_io_ports(&ja_io_ports[space_id - 1U], TRUE);
    } else {
        cr3 = kernel_cr3;
    }
    // Kernel's mappings are global, so they stay in the TLB.
    cpu_write_cr3(cr3);

    current_space_id = space_id;
}

/**
 * @funcname ja_space_get_current
 *
 * @description
 * Returns the current space.
 *
 * @return The space (0: the kernel).
 *
 * @globals
 * @table
 * @row{current_space_id, jet_space_id, The current space}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_X86_64_JA_SPACE_GET_CURRENT_01}:
 *   @p ja_space_get_current() shall give the current space.
 *   @traced_from{SRQ_JET_MEM_001}
 *   @traces_to{LLRQ_SPACE_X86_64_JA_SPACE_GET_CURRENT_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_X86_64_JA_SPACE_GET_CURRENT_01}:
 *   @p ja_space_get_current() shall return @p current_space_id.
 *   @traced_from{HLRQ_SPACE_X86_64_JA_SPACE_GET_CURRENT_01}
 *
 * @design
 * 1. Return @p current_space_id.
 *    @llrref{LLRQ_SPACE_X86_64_JA_SPACE_GET_CURRENT_01}
 *
 * @calls
 * None.
 */
jet_space_id ja_space_get_current (void)
{
    return current_space_id;
}

/**
 * @funcname ja_fp_save
 *
 * @description
 * Saves the FP and SSE registers (fxsave64).
 *
 * @params
 * @table
 * @row{fp_store, jet_fp_store_t *, [in] Where they are saved.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_FP_SAVE_01}: @p ja_fp_save() shall save the floating
 *   point and SSE registers into a store.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_SPACE_JA_FP_SAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_FP_SAVE_01}: @p ja_fp_save() shall execute the
 *   instruction @p fxsave64 once with the store at @p fp_store.
 *   @traced_from{HLRQ_SPACE_JA_FP_SAVE_01}
 *
 * @design
 * 1. Execute the assembly code @p{fxsave64 %0}.
 *    @llrref{LLRQ_SPACE_JA_FP_SAVE_01}
 *
 * @calls
 * None.
 */
void ja_fp_save(jet_fp_store_t* fp_store)
{
    __asm__ volatile ("fxsave64 %0" : "=m" (*fp_store));
}

/**
 * @funcname ja_fp_restore
 *
 * @description
 * Restores the FP and SSE registers (fxrstor64).
 *
 * @params
 * @table
 * @row{fp_store, jet_fp_store_t *, [in] Where they are restored from.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_FP_RESTORE_01}: @p ja_fp_restore() shall load the
 *   floating point and SSE registers from a store.
 *   @traced_from{SRQ_JET_THR_023}
 *   @traces_to{LLRQ_SPACE_JA_FP_RESTORE_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_FP_RESTORE_01}: @p ja_fp_restore() shall execute the
 *   instruction @p fxrstor64 once with the store at @p fp_store.
 *   @traced_from{HLRQ_SPACE_JA_FP_RESTORE_01}
 *
 * @design
 * 1. Execute the assembly code @p{fxrstor64 %0}.
 *    @llrref{LLRQ_SPACE_JA_FP_RESTORE_01}
 *
 * @calls
 * None.
 */
void ja_fp_restore(jet_fp_store_t* fp_store)
{
    __asm__ volatile ("fxrstor64 %0" : : "m" (*fp_store));
}

/**
 * @funcname ja_fp_init
 *
 * @description
 * Initializes the FP and SSE registers: the control words at their reset
 * values, all registers zero.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fp_init_store, static jet_fp_store_t, The initial FP state}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_FP_INIT_01}: @p ja_fp_init() shall give the processor
 *   a clean floating point state: the control words at their reset values and
 *   all registers zero.
 *   @traced_from{SRQ_JET_THR_024}
 *   @traces_to{LLRQ_SPACE_JA_FP_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_FP_INIT_01}: @p ja_fp_init() shall set, in the static
 *   store @p fp_init_store, @p{data[0]} to @p{0x7f}, @p{data[1]} to @p{0x03},
 *   @p{data[24]} to @p{0x80} and @p{data[25]} to @p{0x1f}, and then call
 *   @p ja_fp_restore() once with its address.
 *   @traced_from{HLRQ_SPACE_JA_FP_INIT_01}
 *
 * @design
 * 1. Set @p{fp_init_store.data[0]} to @p{0x7fU}.
 *    @llrref{LLRQ_SPACE_JA_FP_INIT_01}
 * 2. Set @p{fp_init_store.data[1]} to @p{0x03U}.
 *    @llrref{LLRQ_SPACE_JA_FP_INIT_01}
 * 3. Set @p{fp_init_store.data[24]} to @p{0x80U}.
 *    @llrref{LLRQ_SPACE_JA_FP_INIT_01}
 * 4. Set @p{fp_init_store.data[25]} to @p{0x1fU}.
 *    @llrref{LLRQ_SPACE_JA_FP_INIT_01}
 * 5. Call @p ja_fp_restore() with the address of @p fp_init_store.
 *    @llrref{LLRQ_SPACE_JA_FP_INIT_01}
 *
 * @calls
 * - ja_fp_restore()
 */
void ja_fp_init(void)
{
    /* x87 and SSE control words at their reset values, all registers zero. */
    static jet_fp_store_t fp_init_store;
    // FXSAVE area, little-endian: FCW = 0x037f at byte 0, MXCSR = 0x1f80 at
    // byte 24.
    fp_init_store.data[0] = 0x7fU;
    fp_init_store.data[1] = 0x03U;
    fp_init_store.data[24] = 0x80U;
    fp_init_store.data[25] = 0x1fU;

    ja_fp_restore(&fp_init_store);
}
