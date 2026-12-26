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
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/alloc.c to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; discarded
 * results are cast to void; deviations are documented where a guideline
 * can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: heap_end is
 * defined in the function that uses it; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: ja_mem_alloc_aligned() checks
 * the size against the space left before adding it to the address, so a
 * large size can't wrap around past the limit check. Doxygen headers for the
 * file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the declaration of __pok_end is
 * moved to kernel/include/asp/alloc.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/alloc.c (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: moved from
 * kernel/csps/x86_64/alloc.c and kernel/csps/arm64/alloc.c (adapted from
 * the same kernel/arch/x86/alloc.c), which had the same code, to
 * kernel/csps/common/alloc.c, built for both architectures; the
 * identifiers of the requirements no longer name the architecture.
 */

/**
 * @file
 * Memory allocation of the kernel, the same on x86_64 and arm64: the kernel
 * heap after the kernel image, and kernel stacks.
 */

#include <asp/alloc.h>
#include <asp/stack.h>
#include <common.h>
#include <libc.h>
#include <core/debug.h>
#include <bsp/bsp.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated.
 * MISRA C:2025 Rule 18.4 deviation (this file): the heap and the stacks are
 * carved out of memory by adding sizes to addresses.
 */


/**
 * @funcname ja_mem_alloc_aligned
 *
 * @description
 * Allocates memory from the kernel heap, which starts after the kernel image
 * and must stay below the partitions' memory; it is never freed.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size.}
 * @row{alignment, uint32_t, [in] The alignment, a power of 2.}
 * @endtable
 *
 * @return The memory (the kernel stops if the heap overflows).
 *
 * @globals
 * @table
 * @row{__pok_end, char[], The end of the kernel image (linker script)}
 * @endtable
 *
 * @locals
 * @table
 * @row{heap_end, static char *, The end of the heap used so far}
 * @row{res, char *, The memory allocated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_01}: @p ja_mem_alloc_aligned()
 *   shall allocate memory with an alignment from the kernel heap, which starts
 *   after the kernel image, never frees memory and ends below the memory of the
 *   partitions.
 *   @traced_from{SRQ_JET_MEM_010, SRQ_JET_MEM_019}
 *   @traces_to{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}
 * - @hlrid{HLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}: @p ja_mem_alloc_aligned()
 *   shall stop the kernel when an allocation would not end below the memory of
 *   the partitions.
 *   @traced_from{SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_01}
 *
 * @llr
 * - @llrid{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_01}: If @p heap_end rounded up
 *   to @p alignment (@p ALIGN_VAL()) is greater than
 *   @p{BOARD_PARTITION_PHYS_START}, or @p size is greater than
 *   @p{BOARD_PARTITION_PHYS_START} minus that rounded address,
 *   @p ja_mem_alloc_aligned() shall call @p pok_fatal() with
 *   @p{"Kernel heap overflow"}.
 *   @traced_from{HLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}
 * - @llrid{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}: If @p heap_end rounded up
 *   to @p alignment (@p ALIGN_VAL()) is not greater than
 *   @p{BOARD_PARTITION_PHYS_START} and @p size is not greater than
 *   @p{BOARD_PARTITION_PHYS_START} minus that rounded address,
 *   @p ja_mem_alloc_aligned() shall set @p heap_end to the rounded address plus
 *   @p size and return the rounded address, without calling @p pok_fatal().
 *   @traced_from{HLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_01}
 *
 * @design
 * 1. Set @p res to @p{(char *)(ALIGN_VAL((uintptr_t)heap_end, alignment))}.
 *    @llrref{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_01},
 *    @llrref{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}
 * 2. If @p{(uintptr_t)res} is greater than @p{BOARD_PARTITION_PHYS_START} or
 *    @p size is greater than @p{(BOARD_PARTITION_PHYS_START - (uintptr_t)res)}:
 *    @llrref{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_01}
 *    1. Call @p pok_fatal() with the argument @p{"Kernel heap overflow"}.
 * 3. Set @p heap_end to @p{res + size}.
 *    @llrref{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}
 * 4. Return @p res. @llrref{LLRQ_ALLOC_JA_MEM_ALLOC_ALIGNED_02}
 *
 * @calls
 * - ALIGN_VAL()
 * - pok_fatal()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (this file): the kernel heap and the
 * stacks are carved out of physical memory; their addresses are aligned and
 * compared with the board's limits as integers.
 */
void *ja_mem_alloc_aligned (size_t size, uint32_t alignment)
{
  static char *heap_end = __pok_end;

  char *res;

  res = (char *)(ALIGN_VAL((uintptr_t)heap_end, alignment));

  // Kernel heap must not overlap with partitions' memory.
  if (((uintptr_t)res > BOARD_PARTITION_PHYS_START)
      || (size > (BOARD_PARTITION_PHYS_START - (uintptr_t)res))) {
    pok_fatal("Kernel heap overflow");
  }

  heap_end = res + size;

  return res;
}

/**
 * @funcname ja_mem_get_alignment
 *
 * @description
 * Returns the alignment for an object of a size: the largest power of 2 not
 * greater than the size, up to 16.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size.}
 * @endtable
 *
 * @return The alignment.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{alignment, uint32_t, The alignment}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}: @p ja_mem_get_alignment()
 *   shall give the alignment of an object of a size: the largest power of 2 not
 *   greater than the size, at most 16.
 *   @traced_from{SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}
 *
 * @llr
 * - @llrid{LLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}: @p ja_mem_get_alignment()
 *   shall return the largest of 1, 2, 4, 8 and 16 that is not greater than
 *   @p size, and 1 if @p size is 0.
 *   @traced_from{HLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}
 *
 * @design
 * 1. Set @p alignment to @p 1.
 *    @llrref{LLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}
 * 2. While @p alignment is less than @p{16U} and @p{(alignment * 2U)} is less
 *    than or equal to @p{size}:
 *    @llrref{LLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}
 *    1. Multiply @p alignment by @p{2U}.
 * 3. Return @p alignment. @llrref{LLRQ_ALLOC_JA_MEM_GET_ALIGNMENT_01}
 *
 * @calls
 * None.
 */
uint32_t ja_mem_get_alignment (size_t size)
{
  uint32_t alignment = 1;

  // The largest power of 2 not greater than the size, up to 16 (long double).
  while ((alignment < 16U) && ((alignment * 2U) <= size)) {
    alignment *= 2U;
  }

  return alignment;
}

/**
 * @funcname pok_stack_alloc
 *
 * @description
 * Allocates a kernel stack of a size (rounded up to 16 bytes, as the System V
 * ABI and AAPCS64 require), with a zeroed terminating frame at its head (on
 * arm64, the frame record fp, lr).
 *
 * @params
 * @table
 * @row{stack_size, uint32_t, [in] The size.}
 * @endtable
 *
 * @return The head of the stack.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{alignment, const uint32_t, The stack alignment (System V ABI,
 *   AAPCS64)}
 * @row{stack_head, char *, The head of the stack}
 * @row{stack_size_real, uint32_t, The size rounded up}
 * @row{stack_tail, char *, The bottom of the stack}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ALLOC_POK_STACK_ALLOC_01}: @p pok_stack_alloc() shall
 *   allocate a kernel stack of a size rounded up to 16 bytes from the kernel
 *   heap, with a terminating frame of zeros at its head, and give its head.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 *
 * @llr
 * - @llrid{LLRQ_ALLOC_POK_STACK_ALLOC_01}: @p pok_stack_alloc() shall
 *   call @p ja_mem_alloc_aligned() once with @p stack_size rounded up to a
 *   multiple of 16 (@p ALIGN_VAL()) and the alignment 16, set the last 16 bytes
 *   of the memory that it gives to 0 with @p memset(), and return the address
 *   of these 16 bytes.
 *   @traced_from{HLRQ_ALLOC_POK_STACK_ALLOC_01}
 *
 * @design
 * 1. Set @p alignment to @p 16. @llrref{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 * 2. Call @p ALIGN_VAL() with the arguments @p stack_size and @p alignment, and
 *    store the result in @p stack_size_real.
 *    @llrref{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 * 3. Call @p ja_mem_alloc_aligned() with the arguments @p stack_size_real and
 *    @p alignment, and store the result in @p stack_tail.
 *    @llrref{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 * 4. Set @p stack_head to
 *    @p{stack_tail + stack_size_real - (2U * sizeof(uint64_t))}.
 *    @llrref{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 * 5. Call @p memset() with the arguments @p stack_head, @p 0 and
 *    @p{2U * sizeof(uint64_t)}. @llrref{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 * 6. Return @p{(jet_stack_t)stack_head}.
 *    @llrref{LLRQ_ALLOC_POK_STACK_ALLOC_01}
 *
 * @calls
 * - ALIGN_VAL()
 * - ja_mem_alloc_aligned()
 * - memset()
 */
jet_stack_t pok_stack_alloc(uint32_t stack_size)
{
    /*
     * Align stack size.
     *
     * This is needed because we need aligned stack head, not only stack
     * tail. The System V ABI (x86_64) and AAPCS64 (arm64) require
     * 16-byte stack alignment.
     */
    const uint32_t alignment = 16;
    uint32_t stack_size_real = ALIGN_VAL(stack_size, alignment);

    char* stack_tail = ja_mem_alloc_aligned(stack_size_real, alignment);
    /*
     * Reserve area *above* stack and fill it with zeroes.
     * These bytes compose terminated stack frame (on arm64, the frame
     * record fp, lr).
     */
    char* stack_head = stack_tail + stack_size_real - (2U * sizeof(uint64_t));
    (void) memset(stack_head, 0, 2U * sizeof(uint64_t));

    return (jet_stack_t)stack_head;
}
