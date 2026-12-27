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
 * kernel/arch/x86/include/arch/deployment.h to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; ja_spaces_n is a uint32_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct ja_x86_64_space is the
 * typedef ja_x86_64_space_t; Doxygen comments for the file and its types.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/include/arch/deployment.h (the CPU support packages are
 * in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: ja_x86_64_space_t is renamed
 * ja_space_t, the name of the type on arm64 too, so that the code that is
 * the same on both (kernel/csps/common) and the generated deployment.c use
 * one name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: moved from
 * kernel/csps/x86_64/include/arch/deployment.h. The one of arm64,
 * kernel/csps/arm64/include/arch/deployment.h, is removed: it differed only in
 * the name of the last member of ja_space_t, which is table_base on both (it
 * was cr3 and ttbr0).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: jet_kernel_memory_t.
 * Jet_kernel_memory_t has the output buffer of the main console.
 */

/* Definitions which are used in deployment.c */

#ifndef JET_ASP_DEPLOYMENT_H
#define JET_ASP_DEPLOYMENT_H

#include <stdint.h>
#include <stddef.h>

/**
 * @typename ja_space_t
 *
 * @description
 * Description of one user space (one for each partition with memory, in
 * ja_spaces of deployment.c).
 */
typedef struct {
    /**
     * Physical address of memory chunk.
     *
     * If it is set to 0 in deployment.c, it will be filled upon space
     * initialization.
     */
    uintptr_t   phys_base;

    /**
     * Size of the memory (code and static data).
     *
     * Set in deployment.c.
     */
    size_t      size_normal;
    /**
     * Size of the memory (heap).
     *
     * Set in deployment.c.
     */
    size_t      size_heap;
    /**
     * Size of the memory for stacks.
     *
     * Set in deployment.c.
     */
    size_t size_stack;

    /**
     * Total size for partition's use.
     *
     * Calculated upon space initialization.
     */
    size_t size_total;
    /**
     * Offset from the beginning of the space to the ending of the heap.
     *
     * Calculated upon space initialization.
     */
    size_t heap_end;
    /**
     * Memory currently used for stacks.
     */
    size_t size_stack_used;

    /**
     * Value of the register that gives the processor the top-level translation
     * table of this space: CR3 on x86_64, TTBR0_EL1 (translation table and
     * ASID) on arm64.
     *
     * Calculated upon space initialization.
     */
    uint64_t table_base;
} ja_space_t;

/*
 * Array of user space descriptions.
 *
 * Should be defined in deployment.c.
 */
extern ja_space_t ja_spaces[];
extern uint32_t ja_spaces_n;

/**
 * @typename jet_kernel_memory_t
 *
 * @description
 * What the kernel takes from its heap when it starts, in bytes
 * (ja_mem_alloc_aligned()): deployment.c works it out for the configuration.
 * The heap begins with the first page behind the image of the kernel. The
 * kernel doesn't read this. The build does, after the link: it stops if the
 * image and the heap don't fit in front of the partitions
 * (misc/scripts/check_image/elfcheck.py).
 */
typedef struct {
    uint64_t tables; /**< The page tables of all spaces. */
    /**
     * The stacks of the processes and of the kernel, the floating point
     * registers of the processes, and the events of the partitions.
     */
    uint64_t stacks;
    uint64_t messages; /**< The messages in the channels between ports. */
    uint64_t console; /**< The output buffer of the main console. */
    uint64_t end; /**< Where the memory of the partitions begins. */
} jet_kernel_memory_t;

/* Set in deployment.c. */
extern const jet_kernel_memory_t jet_kernel_memory;

#endif /* JET_ASP_DEPLOYMENT_H */
