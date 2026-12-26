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
 * kernel/arch/x86/space.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-04: struct jet_fp_store is defined
 * here (it was private to space.c), for the GDB server.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file, its types (with their members) and
 * its macros.
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros and the declaration of
 * ja_x86_64_user_jump() of kernel/arch/x86_64/space.c are moved here; the
 * Doxygen comment of the file is removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/space.h (the CPU support packages are in kernel/csps);
 * the comments name the new paths. LARGE_PAGE_SIZE is in
 * include/csps/x86_64/cpu/regs.h, shared with the hypervisor.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-25: the bits for the memory of a
 * device (PTE_PWT, PTE_PCD, PTE_DEVICE). What arm64 has too is in
 * <asp/space.h>: ja_space_init(), POK_PARTITION_MEMORY_MAX_SIZE,
 * POK_PARTITION_MEMORY_PHYS_START, PAGE_SIZE, TABLE_ENTRIES and TABLE_INDEX().
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/x86_64/space.h; the comments name the files by their new places.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef POK_X86_64_SPACE_H
#define POK_X86_64_SPACE_H

#include <types.h>
#include "thread.h"
#include <asp/deployment.h>
#include <bsp/bsp.h>
#include <stdint.h>
#include <asp/space.h>
/* Shared with the hypervisor. */
#include <cpu/regs.h>

/**
 * @macroname POK_PARTITION_MEMORY_BASE
 *
 * @description
 * Virtual address where partition's memory starts (in every user space).
 *
 * Should coincide with 'kshd' in the partition's ldscript.
 *
 * On x86_64 (0x40000000, 1 GiB), partitions are below 2 GiB, as required by
 * the default ('small') code model; lower virtual addresses are occupied by
 * the kernel's identity mapping of RAM, which is not accessible from user
 * space.
 *
 * On arm64 (0x100000000, 4 GiB, jetos/csps/arm64/include/private/space.h),
 * lower virtual addresses are occupied by the kernel's identity mapping
 * (devices and RAM), which is accessible only from EL1.
 */
#define POK_PARTITION_MEMORY_BASE 0x40000000ULL

/*
 * Area for fxsave64/fxrstor64: the x87, MMX and SSE registers of a user
 * thread (see ja_fp_save()). The GDB server reads and writes it too.
 *
 * MISRA C:2025 Dir 1.2 deviation: __attribute__((aligned)) is a GNU
 * extension; fxsave64 needs a 16-byte aligned area.
 */
/**
 * @typename jet_fp_store_t
 *
 * @description
 * The floating point registers of a user thread, which ja_fp_save() fills and
 * ja_fp_restore() loads; the GDB server reads and writes them too. On x86_64
 * (jetos/csps/x86_64/include/private/space.h), the area of fxsave64/fxrstor64
 * (the x87, MMX and SSE registers), 16-byte aligned; on arm64
 * (jetos/csps/arm64/include/private/space.h), the FP/SIMD registers, which must
 * correspond to fp.S.
 */
struct jet_fp_store
{
  uint8_t data[512]; /**< x86_64: the FXSAVE area. */
} __attribute__((aligned(16)));

/**
 * @name Page tables
 * The levels of the 4-level page tables (4 KiB pages, 2 MiB large pages); the
 * size of a table is in <asp/space.h>.
 * @{
 */

/**
 * @macroname PML4_SHIFT
 *
 * @description
 * The shift of the PML4 index in a virtual address.
 */
#define PML4_SHIFT 39

/**
 * @macroname PDPT_SHIFT
 *
 * @description
 * The shift of the page directory pointer table index in a virtual address.
 */
#define PDPT_SHIFT 30

/**
 * @macroname PD_SHIFT
 *
 * @description
 * The shift of the page directory index in a virtual address.
 */
#define PD_SHIFT 21

/**
 * @macroname PT_SHIFT
 *
 * @description
 * The shift of the page table index in a virtual address.
 */
#define PT_SHIFT 12

/** @} */

/**
 * @name Page table entry bits
 * Page table entry bits.
 * @{
 */

/**
 * @macroname PTE_P
 *
 * @description
 * Present.
 */
#define PTE_P   (1ULL << 0)

/**
 * @macroname PTE_RW
 *
 * @description
 * Writable.
 */
#define PTE_RW  (1ULL << 1)

/**
 * @macroname PTE_US
 *
 * @description
 * Accessible from user mode (partitions).
 */
#define PTE_US  (1ULL << 2)

/**
 * @macroname PTE_PWT
 *
 * @description
 * Page-level write-through: with PTE_PCD, an index in the PAT of the processor,
 * which gives the type of the memory.
 */
#define PTE_PWT (1ULL << 3)

/**
 * @macroname PTE_PCD
 *
 * @description
 * Page-level cache disable (see PTE_PWT).
 */
#define PTE_PCD (1ULL << 4)

/**
 * @macroname PTE_PS
 *
 * @description
 * A large page (in a page directory entry).
 */
#define PTE_PS  (1ULL << 7)

/**
 * @macroname PTE_G
 *
 * @description
 * Global: kept in the TLB when CR3 changes (the kernel's mappings).
 */
#define PTE_G   (1ULL << 8)

/**
 * @macroname PTE_NX
 *
 * @description
 * Not executable.
 */
#define PTE_NX  (1ULL << 63)

/**
 * @macroname PTE_DEVICE
 *
 * @description
 * The memory of a device: entry 3 of the PAT, which is strong uncacheable after
 * a reset (accesses are neither cached nor joined nor reordered). The kernel
 * doesn't change the PAT.
 */
#define PTE_DEVICE (PTE_PCD | PTE_PWT)

/**
 * @macroname PTE_ADDR_MASK
 *
 * @description
 * The bits of an entry that hold the physical address of the page or of the
 * next table.
 */
#define PTE_ADDR_MASK 0x000ffffffffff000ULL

/** @} */

/**
 * @name Non-leaf entries
 * Access is the intersection of all levels, so non-leaf entries allow
 * everything.
 * @{
 */

/**
 * @macroname PTE_TABLE_USER
 *
 * @description
 * A non-leaf entry of a partition's tables.
 */
#define PTE_TABLE_USER (PTE_P | PTE_RW | PTE_US)

/**
 * @macroname PTE_TABLE_KERNEL
 *
 * @description
 * A non-leaf entry of the kernel's mapping.
 */
#define PTE_TABLE_KERNEL (PTE_P | PTE_RW)

/** @} */

/** @prototypes */
/* Defined in cswitch.S. */
void ja_x86_64_user_jump(jet_stack_t stack_kernel,
    void (JET_USER * entry_user)(void),
    jet_ustack_t stack_user);
/** @endprototypes */

#endif /* !POK_X86_64_SPACE_H */
