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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; __user/__kuser are renamed
 * JET_USER/JET_KUSER.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns. ja_space_switch()'s parameter has the name of its definitions (Rule
 * 8.3).
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; struct jet_space_layout is the typedef jet_space_layout_t, struct
 * jet_fp_store is the typedef jet_fp_store_t; jet_kernel_shared_t is used
 * by its typedef name; Doxygen comments for the file and its types (with their
 * members).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: the comments name kernel/csps (it
 * was kernel/arch).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_memory_block_place() is
 * declared. jet_ustack_t is moved here from
 * kernel/csps/x86_64/include/arch/space.h and
 * kernel/csps/arm64/include/arch/space.h, which had the same code, and from
 * their space.h what was the same there: ja_space_init(), the size of the
 * memory of a partition, and the size of the pages and of the tables.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/include/asp/space.h; the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: JA_SPACES_MEMORY(), with the
 * macros of <arch/space.h>, which each architecture has.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: ja_volumes_place().
 */

#ifndef JET_ASP_SPACE_H
#define JET_ASP_SPACE_H

#include <stdint.h>
#include <types.h>
#include <asp/cswitch.h>
#include <common.h>
#include <errno.h>
#include <uapi/kernel_shared_data.h>
#include <core/memblocks_config.h>
#include <arch/space.h>

/**
 * @typename jet_ustack_t
 *
 * @description
 * The address of a user stack, allocated by ja_ustack_alloc(). 0 is never the
 * address of a stack: it stands for none.
 */
typedef uintptr_t jet_ustack_t;

/**
 * @typename jet_space_id
 *
 * @description
 * Identificator for the (memory) space.
 *
 * Value 0 corresponds to kernel space. Non-zero values correspond to user
 * spaces.
 */
typedef uint8_t jet_space_id;

/**
 * @typename jet_space_layout_t
 *
 * @description
 * Layout of the user space for load partition's code and data.
 */
typedef struct {
    /* 
     * Currently whole space is treated as single chunk.
     * 
     * TODO: There should be division for execute-only, read-only and
     * other sections. But this requires arch support.
     */
    /**
     * Currently whole space is treated as single chunk: its address for the
     * kernel.
     */
    char* kernel_addr;
    char* user_addr; /**< Its address in the partition. */
    size_t size; /**< Its size, in bytes. */
} jet_space_layout_t;

/**
 * @macroname POK_PARTITION_MEMORY_MAX_SIZE
 *
 * @description
 * The maximum size of the memory of one partition, in bytes: 1 GiB, what one
 * entry of a page directory pointer table (x86_64) or of a level-1 table
 * (arm64) maps.
 */
#define POK_PARTITION_MEMORY_MAX_SIZE 0x40000000ULL

/**
 * @macroname POK_PARTITION_MEMORY_PHYS_START
 *
 * @description
 * Beginning of the phys memory used for partitions:
 * @p{BOARD_PARTITION_PHYS_START}, which the board/bsp.h of the board defines.
 */
#define POK_PARTITION_MEMORY_PHYS_START BOARD_PARTITION_PHYS_START

/**
 * @name Translation tables
 * The geometry of the tables that translate the addresses of a space: the page
 * tables of x86_64 and the translation tables of arm64. Pages and tables have
 * 4 KiB on both. x86_64 has 4 levels (PML4_SHIFT to PT_SHIFT,
 * jetos/csps/x86_64/include/private/space.h), and arm64 has 3, for 39-bit
 * virtual addresses (L1_SHIFT to L3_SHIFT, jetos/csps/arm64/include/cpu/mmu.h).
 * @{
 */

/**
 * @macroname PAGE_SIZE
 *
 * @description
 * The size of a page and of a table, in bytes: 4 KiB.
 */
#define PAGE_SIZE 0x1000U

/**
 * @macroname TABLE_ENTRIES
 *
 * @description
 * The number of entries of a table, 64-bit words: 512.
 */
#define TABLE_ENTRIES 512U

/**
 * @macroname TABLE_INDEX
 *
 * @description
 * The index of the entry of a virtual address in the table of a level.
 *
 * @params_macro
 * @row{va, @d{The virtual address.}}
 * @row{shift, @d{The shift of the level: PML4_SHIFT, PDPT_SHIFT, PD_SHIFT or
 *   PT_SHIFT on x86_64; L1_SHIFT, L2_SHIFT or L3_SHIFT on arm64.}}
 * @endtable
 */
#define TABLE_INDEX(va, shift) (((va) >> (shift)) & (TABLE_ENTRIES - 1U))

/**
 * @macroname JA_SPACES_MEMORY
 *
 * @description
 * What ja_space_init() takes from the kernel heap for the tables of all spaces,
 * in bytes. The kernel makes a table only when a page needs it: the
 * configuration knows how many these are.
 *
 * @params_macro
 * @row{spaces, @d{The number of the spaces of the partitions.}}
 * @row{tables, @d{The number of the tables for their pages: one for each 1 GiB
 *   and one for each 2 MiB of addresses in which a space has a page.}}
 * @endtable
 */
#define JA_SPACES_MEMORY(spaces, tables) \
    ((JA_TABLES_KERNEL + (JA_TABLES_SPACE * (uint64_t)(spaces)) \
      + (uint64_t)(tables)) * PAGE_SIZE)

/** @} */

/*
 * Build the tables of the kernel and of all spaces, and switch to those of the
 * kernel (on arm64, this enables the MMU). Called by pok_arch_init().
 */
/** @prototypes */
void ja_space_init(void);

/* Fill layout for given user space. */
void ja_space_layout_get(jet_space_id space_id,
    jet_space_layout_t* space_layout);

/* Return pointer to the heap for given space. */
void* ja_space_get_heap(jet_space_id space_id);

/* Return pointer to the kernel shared data for given space. */
jet_kernel_shared_t* JET_KUSER ja_space_shared_data(
    jet_space_id space_id);

/*
 * Jump to the user space.
 * 
 * Kernel stack passed as 'sp' will be used in interrupts/syscalls.
 */
void ja_user_space_jump(
    jet_stack_t stack_kernel,
    jet_space_id space_id, /* Actually, unused (should already be set with ja_space_switch). */
    void (JET_USER * entry_user)(void),
    jet_ustack_t stack_user);

/*
 * Switch to given space.
 */
void   ja_space_switch (jet_space_id space_id);

/*
 * Return id of current space.
 */
jet_space_id ja_space_get_current (void);

/* 
 * (Re)initialize user stacks allocator for given space.
 * 
 * 'space_id' shouldn't be 0.
 */
void ja_ustack_init (jet_space_id space_id);

/*
 * Allocates user stack for given space.
 * 
 * In case of insufficient memory returns 0.
 * 
 * 'space_id' shouldn't be 0.
 */
jet_ustack_t ja_ustack_alloc (jet_space_id space_id, size_t stack_size);

/*
 * The physical address of a memory block: that of the device, or RAM from the
 * address at 'phys_next', which then goes on after the block.
 */
uintptr_t ja_memory_block_place(const memory_block_t* mblock, size_t size,
    uintptr_t* phys_next);

// Gives the volumes their RAM, which begins behind an address.
void ja_volumes_place(uintptr_t phys_first);

/** @endprototypes */

/*
 * Place for store floating point registers.
 * 
 * Kernel code doesn't use floating point operations,
 * so floating point registers needs to be stored only when switching
 * to other user space thread.
 */
/*
 * The floating point registers of a thread, which each architecture
 * defines (jetos/csps/<arch>/include/private/space.h); used by pointer.
 */
typedef struct jet_fp_store jet_fp_store_t;

/* 
 * Allocate place for store floating point registers.
 * 
 * May be called only during OS init.
 */
/** @prototypes */
jet_fp_store_t* ja_alloc_fp_store(void);

/* Save floating point registers into given place. */
void ja_fp_save(jet_fp_store_t* fp_store);

/* Restore floating point registers into given place. */
void ja_fp_restore(jet_fp_store_t* fp_store);

/* Initialize floating point registers with zero. */
void ja_fp_init(void);

/** @endprototypes */


#endif /* JET_ASP_SPACE_H */
