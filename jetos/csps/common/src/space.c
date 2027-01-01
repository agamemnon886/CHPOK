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
 * pok_phys_to_virt(), which had the same code in
 * kernel/csps/x86_64/space.c and kernel/csps/arm64/space.c, are moved to
 * kernel/csps/common/space.c, built for both architectures (the page
 * tables stay in the files of the architectures); they use ja_space_t,
 * the type of both (it was ja_x86_64_space_t and ja_arm64_space_t); the
 * identifiers of the requirements no longer name the architecture.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_memory_block_place(), which
 * gives a memory block its RAM (from memory_blocks_init() of both
 * architectures) or the place of its device. ja_space_t is in
 * <asp/deployment.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/common/space.c; the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: ja_volumes_place(), which gives
 * the volumes their RAM.
 */

/**
 * @file
 * The parts of the memory spaces of the partitions that are the same on
 * x86_64 and arm64: their layout, shared data, heap and user stacks, the
 * place of the memory blocks and of the volumes, the floating point stores, and
 * the translation of addresses of the current space (the page tables are in
 * jetos/csps/x86_64/src/space.c and jetos/csps/arm64/src/space.c).
 */

#include <types.h>
#include <libc.h>
#include <assert.h>

#include <asp/alloc.h>
#include <asp/space.h>
#include <asp/memory.h>
#include <asp/deployment.h>
#include <bsp/bsp.h>
#include <core/debug.h>
#include <core/memblocks_config.h>
#include <fs/volume.h>

/* The private header of the architecture (jetos/csps/<arch>). */
#include "space.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated.
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): the memory of
 * the partitions and of the volumes is described by physical addresses, which
 * are converted to pointers (the kernel maps physical memory one-to-one), and
 * user addresses are fixed integers converted to pointers.
 */

/**
 * @funcname ja_space_layout_get
 *
 * @description
 * Returns the layout of a space: its kernel and user addresses and size.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @row{space_layout, jet_space_layout_t *, [out] Where the layout is stored.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}: @p ja_space_layout_get()
 *   shall give the kernel address, the user address and the size of the code
 *   and data of a space.
 *   @traced_from{SRQ_JET_MEM_001, SRQ_JET_PART_002, SRQ_JET_PART_012}
 *   @traces_to{LLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}: @p ja_space_layout_get()
 *   shall set, at @p space_layout, @p kernel_addr to @p phys_base of
 *   @p{ja_spaces[space_id - 1]}, @p user_addr to @p{POK_PARTITION_MEMORY_BASE}
 *   and @p size to @p size_normal of @p{ja_spaces[space_id - 1]}.
 *   @traced_from{HLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}
 *
 * @design
 * 1. Set @p{space_layout->kernel_addr} to
 *    @p{(char*)ja_spaces[space_id - 1U].phys_base}.
 *    @llrref{LLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}
 * 2. Set @p{space_layout->user_addr} to
 *    @p{(char* JET_USER)POK_PARTITION_MEMORY_BASE}.
 *    @llrref{LLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}
 * 3. Set @p{space_layout->size} to @p{ja_spaces[space_id - 1U].size_normal}.
 *    @llrref{LLRQ_SPACE_JA_SPACE_LAYOUT_GET_01}
 *
 * @calls
 * None.
 */
void ja_space_layout_get(jet_space_id space_id,
    jet_space_layout_t* space_layout)
{
    assert((space_id != 0U) && (space_id <= ja_spaces_n));

    space_layout->kernel_addr = (char*)ja_spaces[space_id - 1U].phys_base;
    space_layout->user_addr = (char* JET_USER)POK_PARTITION_MEMORY_BASE;
    space_layout->size = ja_spaces[space_id - 1U].size_normal;
}

/**
 * @funcname ja_space_shared_data
 *
 * @description
 * Returns the kernel address of the data that the kernel shares with a space
 * (at the start of its memory).
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @endtable
 *
 * @return The shared data.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_space_t *, The space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_SPACE_SHARED_DATA_01}: @p ja_space_shared_data()
 *   shall give the kernel address of the area that the kernel shares with a
 *   space, at the start of its memory.
 *   @traced_from{SRQ_JET_MEM_009}
 *   @traces_to{LLRQ_SPACE_JA_SPACE_SHARED_DATA_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_SPACE_SHARED_DATA_01}: @p ja_space_shared_data()
 *   shall return @p phys_base of @p{ja_spaces[space_id - 1]} as a pointer.
 *   @traced_from{HLRQ_SPACE_JA_SPACE_SHARED_DATA_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_SPACE_JA_SPACE_SHARED_DATA_01}
 * 2. Return @p{(jet_kernel_shared_t* JET_KUSER)space->phys_base}.
 *    @llrref{LLRQ_SPACE_JA_SPACE_SHARED_DATA_01}
 *
 * @calls
 * None.
 */
jet_kernel_shared_t* JET_KUSER ja_space_shared_data(
    jet_space_id space_id)
{
    ja_space_t* space = &ja_spaces[space_id - 1U];
    return (jet_kernel_shared_t* JET_KUSER)space->phys_base;
}

/**
 * @funcname ja_space_get_heap
 *
 * @description
 * Returns the user address of a space's heap.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @endtable
 *
 * @return The heap.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_space_t *, The space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_SPACE_GET_HEAP_01}: @p ja_space_get_heap() shall
 *   give the user address of the heap of a space.
 *   @traced_from{SRQ_JET_MEM_001}
 *   @traces_to{LLRQ_SPACE_JA_SPACE_GET_HEAP_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_SPACE_GET_HEAP_01}: @p ja_space_get_heap() shall
 *   return @p{POK_PARTITION_MEMORY_BASE} plus @p heap_end minus @p size_heap of
 *   @p{ja_spaces[space_id - 1]}.
 *   @traced_from{HLRQ_SPACE_JA_SPACE_GET_HEAP_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_SPACE_JA_SPACE_GET_HEAP_01}
 * 2. Return @p{(void JET_USER*)(POK_PARTITION_MEMORY_BASE + space->heap_end -}
 *    @p{space->size_heap)}. @llrref{LLRQ_SPACE_JA_SPACE_GET_HEAP_01}
 *
 * @calls
 * None.
 */
void JET_USER* ja_space_get_heap(jet_space_id space_id)
{
   ja_space_t* space = &ja_spaces[space_id - 1U];

   return (void JET_USER*)(POK_PARTITION_MEMORY_BASE + space->heap_end
                           - space->size_heap);
}

/**
 * @funcname ja_ustack_init
 *
 * @description
 * Frees every user stack of a space (partition restart).
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @endtable
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_space_t *, The space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_USTACK_INIT_01}: @p ja_ustack_init() shall free
 *   all the user stacks of a space.
 *   @traced_from{SRQ_JET_MEM_018}
 *   @traces_to{LLRQ_SPACE_JA_USTACK_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_USTACK_INIT_01}: @p ja_ustack_init() shall set
 *   @p size_stack_used of @p{ja_spaces[space_id - 1]} to 0.
 *   @traced_from{HLRQ_SPACE_JA_USTACK_INIT_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_SPACE_JA_USTACK_INIT_01}
 * 2. Set @p{space->size_stack_used} to @p 0.
 *    @llrref{LLRQ_SPACE_JA_USTACK_INIT_01}
 *
 * @calls
 * None.
 */
void ja_ustack_init (jet_space_id space_id)
{
    assert(space_id != 0U);

    ja_space_t* space = &ja_spaces[space_id - 1U];

    space->size_stack_used = 0;
}

/**
 * @funcname ja_ustack_alloc
 *
 * @description
 * Allocates a user stack in a space's stack area (from the top down, 16-byte
 * aligned).
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @row{stack_size, size_t, [in] The size (from the user).}
 * @endtable
 *
 * @return The head of the stack, or 0 if there is no room.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, jet_ustack_t, The head of the stack}
 * @row{size_stack_free, size_t, The free stack area}
 * @row{size_stack_new, size_t, The stack area used after the allocation}
 * @row{space, ja_space_t *, The space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_USTACK_ALLOC_01}: If the stack area of a space
 *   has room for @p stack_size bytes rounded up to a multiple of 16,
 *   @p ja_ustack_alloc() shall take the stack from the area, from its top down,
 *   and return the user address of its head.
 *   @traced_from{SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 * - @hlrid{HLRQ_SPACE_JA_USTACK_ALLOC_02}: If the stack area of a space
 *   has no room for @p stack_size bytes, @p ja_ustack_alloc() shall return 0
 *   without taking a stack.
 *   @traced_from{SRQ_JET_MEM_008}
 *   @traces_to{LLRQ_SPACE_JA_USTACK_ALLOC_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_USTACK_ALLOC_01}: If @p stack_size is greater
 *   than the free stack size of @p{ja_spaces[space_id - 1]} (@p size_stack
 *   minus @p size_stack_used) rounded down to a multiple of 16,
 *   @p ja_ustack_alloc() shall return 0 and leave @p size_stack_used as it is.
 *   @traced_from{HLRQ_SPACE_JA_USTACK_ALLOC_02}
 * - @llrid{LLRQ_SPACE_JA_USTACK_ALLOC_02}: If @p stack_size is not
 *   greater than the free stack size of @p{ja_spaces[space_id - 1]} rounded
 *   down to a multiple of 16, @p ja_ustack_alloc() shall return
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p size_total minus @p size_stack_used
 *   of the space, and add @p stack_size rounded up to 16 (@p ALIGN_VAL()) to
 *   @p size_stack_used.
 *   @traced_from{HLRQ_SPACE_JA_USTACK_ALLOC_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_01},
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 * 2. Set @p size_stack_free to @p{space->size_stack - space->size_stack_used}.
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_01},
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 * 3. If @p stack_size is greater than @p{(size_stack_free & ~(size_t)15U)}:
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_01}
 *    1. Return @p 0.
 * 4. Set @p size_stack_new to
 *    @p{space->size_stack_used + ALIGN_VAL(stack_size, 16)}.
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 * 5. Set @p result to @p{POK_PARTITION_MEMORY_BASE + space->size_total -
 *    space->size_stack_used}. @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 * 6. Set @p{space->size_stack_used} to @p size_stack_new.
 *    @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 * 7. Return @p result. @llrref{LLRQ_SPACE_JA_USTACK_ALLOC_02}
 *
 * @calls
 * - ALIGN_VAL()
 */
jet_ustack_t ja_ustack_alloc (jet_space_id space_id, size_t stack_size)
{
    assert(space_id != 0U);

    ja_space_t* space = &ja_spaces[space_id - 1U];

    /*
     * stack_size comes from the user (CREATE_PROCESS): it is compared with
     * the free space before it is aligned, so that the sum can't wrap
     * around.
     */
    size_t size_stack_free = space->size_stack - space->size_stack_used;
    if(stack_size > (size_stack_free & ~(size_t)15U)) {
        return 0;
    }

    size_t size_stack_new = space->size_stack_used + ALIGN_VAL(stack_size, 16);

    jet_ustack_t result = POK_PARTITION_MEMORY_BASE + space->size_total
        - space->size_stack_used;

    space->size_stack_used = size_stack_new;

    return result;
}

/**
 * @funcname ja_memory_block_place
 *
 * @description
 * Finds the physical memory of a memory block, for memory_blocks_init() of the
 * architecture: the place of a device, which the configuration gives, or the
 * next free RAM, which is cleared. A device in the RAM and a lack of RAM are
 * fatal.
 *
 * @params
 * @table
 * @row{mblock, const memory_block_t *, [in] The memory block.}
 * @row{size, size_t, [in] Its size, a multiple of the page size.}
 * @row{phys_next, uintptr_t *, [in,out] The next free physical address of the
 *   RAM.}
 * @endtable
 *
 * @return The physical address of the block.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{phys, uintptr_t, The physical address of the block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_01}: For the memory of a device,
 *   @p ja_memory_block_place() shall give the physical address of the
 *   configuration and leave the memory and the free RAM as they are.
 *   @traced_from{SRQ_JET_MEM_021, SRQ_JET_MEM_023}
 *   @traces_to{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_01}
 * - @hlrid{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_02}: For the memory of a device
 *   whose physical address is not page aligned or of which a part is in the RAM
 *   of the board, @p ja_memory_block_place() shall stop the kernel, with a
 *   message.
 *   @traced_from{SRQ_JET_MEM_024, SRQ_JET_BOOT_005, SRQ_JET_BOOT_008}
 *   @traces_to{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_02}
 * - @hlrid{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}: For a block of RAM,
 *   @p ja_memory_block_place() shall give the address of the next free pages of
 *   the RAM, cleared, which are not free any more.
 *   @traced_from{SRQ_JET_MEM_004, SRQ_JET_MEM_014}
 *   @traces_to{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}
 * - @hlrid{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_04}: For a block of RAM that the
 *   free RAM cannot hold, @p ja_memory_block_place() shall stop the kernel,
 *   with a message.
 *   @traced_from{SRQ_JET_BOOT_005, SRQ_JET_BOOT_008}
 *   @traces_to{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_04}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_01}: If @p is_device of @p mblock
 *   is true, its @p phys_addr is a multiple of @p{PAGE_SIZE}, and @p phys_addr
 *   is not less than @p{BOARD_RAM_BASE + BOARD_RAM_SIZE} or @p phys_addr plus
 *   @p size is not greater than @p{BOARD_RAM_BASE}, @p ja_memory_block_place()
 *   shall return @p phys_addr, without calling @p memset() and with the value
 *   at @p phys_next as it was.
 *   @traced_from{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_01}
 * - @llrid{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_02}: If @p is_device of @p mblock
 *   is true, and its @p phys_addr is not a multiple of @p{PAGE_SIZE}, or
 *   @p phys_addr is less than @p{BOARD_RAM_BASE + BOARD_RAM_SIZE} and
 *   @p phys_addr plus @p size is greater than @p{BOARD_RAM_BASE},
 *   @p ja_memory_block_place() shall call @p printf() with @p{"Memory block
 *   '%%s' of a device at 0x%%lx: physical address should be page-aligned and
 *   outside the RAM [0x%%llx; 0x%%llx)\n"}, the name of the block,
 *   @p phys_addr, @p{BOARD_RAM_BASE} and @p{BOARD_RAM_BASE + BOARD_RAM_SIZE},
 *   and then @p pok_fatal() with @p{"Wrong memory block configuration"}.
 *   @traced_from{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_02}
 * - @llrid{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}: If @p is_device of @p mblock
 *   is false, and the value at @p phys_next rounded up to @p{PAGE_SIZE} plus
 *   @p size is not greater than @p{BOARD_RAM_BASE + BOARD_RAM_SIZE},
 *   @p ja_memory_block_place() shall set the @p size bytes at that rounded
 *   address to 0 with @p memset(), store the address after them at
 *   @p phys_next, and return the rounded address.
 *   @traced_from{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}
 * - @llrid{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_04}: If @p is_device of @p mblock
 *   is false, and the value at @p phys_next rounded up to @p{PAGE_SIZE} plus
 *   @p size is greater than @p{BOARD_RAM_BASE + BOARD_RAM_SIZE},
 *   @p ja_memory_block_place() shall call @p pok_fatal() with
 *   @p{"Not enough memory for memory blocks"}.
 *   @traced_from{HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_04}
 *
 * @design
 * 1. If @p{mblock->is_device} is true:
 *    @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_01},
 *    @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_02}
 *    1. Set @p phys to @p{mblock->phys_addr}.
 *    2. If @p{(phys & (PAGE_SIZE - 1U))} is not equal to @p{0U}, or @p phys is
 *       less than @p{(BOARD_RAM_BASE + BOARD_RAM_SIZE)} and @p{(phys + size)}
 *       is greater than @p{BOARD_RAM_BASE}:
 *       @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_02}
 *       1. Call @p printf() with the arguments
 *          @p{"Memory block '%%s' of a device at 0x%%lx: physical address "}
 *          @p{"should be page-aligned and outside the RAM "}
 *          @p{"[0x%%llx; 0x%%llx)\n"}, @p{mblock->name},
 *          @p{(unsigned long)phys}, @p{BOARD_RAM_BASE} and
 *          @p{BOARD_RAM_BASE + BOARD_RAM_SIZE}.
 *       2. Call @p pok_fatal() with the argument
 *          @p{"Wrong memory block configuration"}.
 * 2. Otherwise: @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03},
 *    @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_04}
 *    1. Call @p ALIGN_VAL() with the arguments @p{*phys_next} and
 *       @p{PAGE_SIZE}, and store the result in @p phys.
 *    2. If @p{(phys + size)} is greater than
 *       @p{(BOARD_RAM_BASE + BOARD_RAM_SIZE)}:
 *       @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_04}
 *       1. Call @p pok_fatal() with the argument
 *          @p{"Not enough memory for memory blocks"}.
 *    3. Call @p memset() with the arguments @p{(void*)phys}, @p 0 and @p size.
 *       @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}
 *    4. Set @p{*phys_next} to @p{phys + size}.
 *       @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}
 * 3. Return @p phys. @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_01},
 *    @llrref{LLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03}
 *
 * @calls
 * - printf()
 * - pok_fatal()
 * - ALIGN_VAL()
 * - memset()
 */
uintptr_t ja_memory_block_place(const memory_block_t* mblock, size_t size,
    uintptr_t* phys_next)
{
    uintptr_t phys;

    if (mblock->is_device) {
        phys = mblock->phys_addr;

        if (((phys & (PAGE_SIZE - 1U)) != 0U)
            || ((phys < (BOARD_RAM_BASE + BOARD_RAM_SIZE))
                && ((phys + size) > BOARD_RAM_BASE)))
        {
            // A partition would reach the memory of others through the block.
            (void) printf(
                "Memory block '%s' of a device at 0x%lx: physical address "
                "should be page-aligned and outside the RAM "
                "[0x%llx; 0x%llx)\n",
                mblock->name, (unsigned long)phys,
                BOARD_RAM_BASE, BOARD_RAM_BASE + BOARD_RAM_SIZE);
            pok_fatal("Wrong memory block configuration");
        }
    } else {
        phys = ALIGN_VAL(*phys_next, PAGE_SIZE);

        if ((phys + size) > (BOARD_RAM_BASE + BOARD_RAM_SIZE)) {
            pok_fatal("Not enough memory for memory blocks");
        }

        (void) memset((void*)phys, 0, size);
        *phys_next = phys + size;
    }

    return phys;
}

/**
 * @funcname ja_volumes_place
 *
 * @description
 * Gives each volume its RAM, behind that of the partitions and of the memory
 * blocks. Only the kernel can use it. That the RAM of the board is large enough
 * is checked when the module is built.
 *
 * @params
 * @table
 * @row{phys_first, uintptr_t, [in] The first free physical address.}
 * @endtable
 *
 * @globals
 * @table
 * @row{jet_volumes, jet_volume_t[], The volumes of the module}
 * @row{jet_volumes_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a volume}
 * @row{phys, uintptr_t, The next free physical address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_VOLUMES_PLACE_01}: @p ja_volumes_place() shall give
 *   each volume as many bytes of RAM as the configuration says, which begin at
 *   @p phys_first or behind it and which nothing else has.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_032}
 *   @traces_to{LLRQ_SPACE_JA_VOLUMES_PLACE_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_VOLUMES_PLACE_01}: For each of the first
 *   @p jet_volumes_n elements of @p{jet_volumes}, in their order,
 *   @p ja_volumes_place() shall set @p memory to the next free address, which
 *   is @p phys_first rounded up to @p{PAGE_SIZE} for the first one, and the one
 *   before plus the @p size of that element for each other one.
 *   @traced_from{HLRQ_SPACE_JA_VOLUMES_PLACE_01}
 *
 * @design
 * 1. Call @p ALIGN_VAL() with the arguments @p phys_first and @p{PAGE_SIZE},
 *    and store the result in @p phys. @llrref{LLRQ_SPACE_JA_VOLUMES_PLACE_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{jet_volumes_n}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_SPACE_JA_VOLUMES_PLACE_01}
 *    1. Set @p{jet_volumes[i].memory} to @p{(char*)phys}.
 *    2. Add @p{jet_volumes[i].size} to @p phys.
 *
 * @calls
 * - ALIGN_VAL()
 */
void ja_volumes_place(uintptr_t phys_first)
{
    // deployment.c checks at build time that the RAM is large enough.
    uintptr_t phys = ALIGN_VAL(phys_first, PAGE_SIZE);

    for (uint32_t i = 0U; i < jet_volumes_n; i++) {
        jet_volumes[i].memory = (char*)phys;
        phys += jet_volumes[i].size;
    }
}

/**
 * @funcname ja_alloc_fp_store
 *
 * @description
 * Allocates a zeroed FP store (16-byte aligned, as fxsave64 needs it on
 * x86_64). May be called only during OS init.
 *
 * @return The FP store.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{res, jet_fp_store_t *, The FP store}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_JA_ALLOC_FP_STORE_01}: @p ja_alloc_fp_store() shall
 *   give a floating point store of zeros from the kernel heap, 16-byte aligned.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_SPACE_JA_ALLOC_FP_STORE_01}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_JA_ALLOC_FP_STORE_01}: @p ja_alloc_fp_store() shall
 *   call @p ja_mem_alloc_aligned() once with the size of @p jet_fp_store_t and
 *   16, set the bytes that it gives to 0 with @p memset(), and return their
 *   address.
 *   @traced_from{HLRQ_SPACE_JA_ALLOC_FP_STORE_01}
 *
 * @design
 * 1. Call @p ja_mem_alloc_aligned() with the arguments @p{sizeof(*res)} and
 *    @p 16, and store the result in @p res.
 *    @llrref{LLRQ_SPACE_JA_ALLOC_FP_STORE_01}
 * 2. Call @p memset() with the arguments @p res, @p 0 and @p{sizeof(*res)}.
 *    @llrref{LLRQ_SPACE_JA_ALLOC_FP_STORE_01}
 * 3. Return @p res. @llrref{LLRQ_SPACE_JA_ALLOC_FP_STORE_01}
 *
 * @calls
 * - ja_mem_alloc_aligned()
 * - memset()
 */
jet_fp_store_t* ja_alloc_fp_store(void)
{
    jet_fp_store_t* res = ja_mem_alloc_aligned(sizeof(*res), 16);

    (void) memset(res, 0, sizeof(*res));

    return res;
}

/**
 * @funcname pok_virt_to_phys
 *
 * @description
 * Returns the physical address of a user address of the current space (old POK
 * interface); a bad address is fatal.
 *
 * @params
 * @table
 * @row{virt, uintptr_t, [in] The user address.}
 * @endtable
 *
 * @return The physical address.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_space_t *, The current space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_POK_VIRT_TO_PHYS_01}: @p pok_virt_to_phys() shall
 *   give the physical address of a user address of the current space, and stop
 *   the kernel for an address outside the space.
 *   @traced_from{SRQ_JET_MEM_011, SRQ_JET_MEM_020}
 *   @traces_to{LLRQ_SPACE_POK_VIRT_TO_PHYS_01,
 *     LLRQ_SPACE_POK_VIRT_TO_PHYS_02}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_POK_VIRT_TO_PHYS_01}: If @p virt is less than
 *   @p{POK_PARTITION_MEMORY_BASE}, or is greater than
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p size_total of the current space
 *   (@p{ja_spaces[ja_space_get_current() - 1]}), @p pok_virt_to_phys() shall
 *   call @p printf() with
 *   @p{"pok_virt_to_phys: wrong virtual address 0x%%lx\n"} and @p virt, and
 *   then @p pok_fatal() with @p{"wrong pointer in pok_virt_to_phys\n"}.
 *   @traced_from{HLRQ_SPACE_POK_VIRT_TO_PHYS_01}
 * - @llrid{LLRQ_SPACE_POK_VIRT_TO_PHYS_02}: If @p virt is not less than
 *   @p{POK_PARTITION_MEMORY_BASE} and is not greater than
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p size_total of the current space,
 *   @p pok_virt_to_phys() shall return @p virt minus
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p phys_base of the current space,
 *   without calling @p pok_fatal().
 *   @traced_from{HLRQ_SPACE_POK_VIRT_TO_PHYS_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[ja_space_get_current() - 1U]}.
 *    @llrref{LLRQ_SPACE_POK_VIRT_TO_PHYS_01},
 *    @llrref{LLRQ_SPACE_POK_VIRT_TO_PHYS_02}
 * 2. If @p virt is less than @p{POK_PARTITION_MEMORY_BASE} or @p virt is
 *    greater than @p{(POK_PARTITION_MEMORY_BASE + space->size_total)}:
 *    @llrref{LLRQ_SPACE_POK_VIRT_TO_PHYS_01}
 *    1. Call @p printf() with the arguments
 *       @p{"pok_virt_to_phys: wrong virtual address 0x%%lx\n"} and
 *       @p{(unsigned long)virt}.
 *    2. Call @p pok_fatal() with the argument
 *       @p{"wrong pointer in pok_virt_to_phys\n"}.
 * 3. Return @p{virt - POK_PARTITION_MEMORY_BASE + space->phys_base}.
 *    @llrref{LLRQ_SPACE_POK_VIRT_TO_PHYS_02}
 *
 * @calls
 * - ja_space_get_current()
 * - printf()
 * - pok_fatal()
 */
uintptr_t pok_virt_to_phys(uintptr_t virt)
{
    ja_space_t* space = &ja_spaces[ja_space_get_current() - 1U];

    if((virt < POK_PARTITION_MEMORY_BASE)
        || (virt > (POK_PARTITION_MEMORY_BASE + space->size_total)))
    {
        // Fatal error despite it is called from user space!!
        (void) printf("pok_virt_to_phys: wrong virtual address 0x%lx\n",
                      (unsigned long)virt);
        pok_fatal("wrong pointer in pok_virt_to_phys\n");
    }

    return virt - POK_PARTITION_MEMORY_BASE + space->phys_base;
}

/**
 * @funcname pok_phys_to_virt
 *
 * @description
 * Returns the user address of a physical address of the current space (old POK
 * interface); a bad address is fatal.
 *
 * @params
 * @table
 * @row{phys, uintptr_t, [in] The physical address.}
 * @endtable
 *
 * @return The user address.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_space_t *, The current space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SPACE_POK_PHYS_TO_VIRT_01}: @p pok_phys_to_virt() shall
 *   give the user address of a physical address of the current space, and stop
 *   the kernel for an address outside the space.
 *   @traced_from{SRQ_JET_MEM_011, SRQ_JET_MEM_020}
 *   @traces_to{LLRQ_SPACE_POK_PHYS_TO_VIRT_01,
 *     LLRQ_SPACE_POK_PHYS_TO_VIRT_02}
 *
 * @llr
 * - @llrid{LLRQ_SPACE_POK_PHYS_TO_VIRT_01}: If @p phys is less than
 *   @p phys_base of the current space
 *   (@p{ja_spaces[ja_space_get_current() - 1]}), or is not less than its
 *   @p phys_base plus @p size_total, @p pok_phys_to_virt() shall call
 *   @p printf() with @p{"pok_phys_to_virt: wrong physical address 0x%%lx\n"}
 *   and @p phys, and then @p pok_fatal() with
 *   @p{"wrong pointer in pok_phys_to_virt\n"}.
 *   @traced_from{HLRQ_SPACE_POK_PHYS_TO_VIRT_01}
 * - @llrid{LLRQ_SPACE_POK_PHYS_TO_VIRT_02}: If @p phys is not less than
 *   @p phys_base of the current space and is less than its @p phys_base plus
 *   @p size_total, @p pok_phys_to_virt() shall return @p phys minus
 *   @p phys_base plus @p{POK_PARTITION_MEMORY_BASE}, without calling
 *   @p pok_fatal().
 *   @traced_from{HLRQ_SPACE_POK_PHYS_TO_VIRT_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[ja_space_get_current() - 1U]}.
 *    @llrref{LLRQ_SPACE_POK_PHYS_TO_VIRT_01},
 *    @llrref{LLRQ_SPACE_POK_PHYS_TO_VIRT_02}
 * 2. If @p phys is less than @p{space->phys_base} or @p phys is greater than or
 *    equal to @p{(space->phys_base + space->size_total)}:
 *    @llrref{LLRQ_SPACE_POK_PHYS_TO_VIRT_01}
 *    1. Call @p printf() with the arguments
 *       @p{"pok_phys_to_virt: wrong physical address 0x%%lx\n"} and
 *       @p{(unsigned long)phys}.
 *    2. Call @p pok_fatal() with the argument
 *       @p{"wrong pointer in pok_phys_to_virt\n"}.
 * 3. Return @p{phys - space->phys_base + POK_PARTITION_MEMORY_BASE}.
 *    @llrref{LLRQ_SPACE_POK_PHYS_TO_VIRT_02}
 *
 * @calls
 * - ja_space_get_current()
 * - printf()
 * - pok_fatal()
 */
uintptr_t pok_phys_to_virt(uintptr_t phys)
{
    ja_space_t* space = &ja_spaces[ja_space_get_current() - 1U];

    if((phys < space->phys_base)
        || (phys >= (space->phys_base + space->size_total)))
    {
        // Fatal error despite it is called from user space!!
        (void) printf("pok_phys_to_virt: wrong physical address 0x%lx\n",
                      (unsigned long)phys);
        pok_fatal("wrong pointer in pok_phys_to_virt\n");
    }

    return phys - space->phys_base + POK_PARTITION_MEMORY_BASE;
}
