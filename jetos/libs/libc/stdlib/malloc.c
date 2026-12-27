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
 * Modified by Kirill Brazhnikov, 2026-12-12: the end block of the arena is made
 * at the first allocation (open_arena()), no longer at the start of the
 * partition, so that smalloc() can use the whole heap: a heap of exactly the
 * size of the ARINC 653 objects of the partition is no longer too small.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * malloc(), calloc(), realloc(), reallocarray(), aligned_alloc() and free()
 * of libc: a TLSF allocator (two-level segregated fit), whose
 * calls take a time that doesn't depend on the earlier allocations, on the
 * arena of the heap of the partition that grows down from its end.
 */

/**
 * @file
 * malloc(), calloc(), realloc(), reallocarray(), aligned_alloc() and free() of
 * libc.
 */

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <smalloc.h>
#include <msection.h>
#include <kernel_shared_data.h>
#include <core/syscall.h>

/*
 * MISRA C:2025 Rule 5.10 and Rule 21.3 deviation (this file): this is the
 * allocator of libc, which defines and calls the standard allocation functions,
 * and __malloc_init(), a name reserved for the implementation.
 */

/* The state of the allocator: its lock, its arena and its free lists. */
static malloc_state_t state;

/**
 * @funcname lowest_bit
 *
 * @description
 * Gives the index of the lowest bit set of a bitmap of classes.
 *
 * @params
 * @table
 * @row{map, uint32_t, [in] The bitmap, not 0.}
 * @endtable
 *
 * @return The index of the lowest bit set, 0 to 31.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{index, uint32_t, The index of the bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_LOWEST_BIT_01}: If @p map is not 0, @p lowest_bit()
 *   shall return the index of its lowest bit set, after at most 31 passes of
 *   its loop.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023, SRQ_LIBC_STDLIB_026}
 *   @traces_to{LLRQ_LIBC_MALLOC_LOWEST_BIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_LOWEST_BIT_01}: @p lowest_bit() shall test the bits
 *   of @p map from bit 0 up, and return the index of the first one set.
 *   @traced_from{HLRQ_LIBC_MALLOC_LOWEST_BIT_01}
 *
 * @design
 * 1. Set @p index to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_LOWEST_BIT_01}
 * 2. While @p{(map >> index) & 1U} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_MALLOC_LOWEST_BIT_01}
 *    1. Increment @p index.
 * 3. Return @p index. @llrref{LLRQ_LIBC_MALLOC_LOWEST_BIT_01}
 *
 * @calls
 * None.
 */
static uint32_t lowest_bit(uint32_t map)
{
    uint32_t index = 0U;

    while (((map >> index) & 1U) == 0U) {
        index++;
    }
    return index;
}

/**
 * @funcname highest_bit
 *
 * @description
 * Gives the index of the highest bit set of a size.
 *
 * @params
 * @table
 * @row{value, size_t, [in] The size, not 0.}
 * @endtable
 *
 * @return The index of the highest bit set, 0 to 63.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{index, uint32_t, The index of the bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_HIGHEST_BIT_01}: If @p value is not 0,
 *   @p highest_bit() shall return the index of its highest bit set, after at
 *   most 63 passes of its loop.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023,
 *     SRQ_LIBC_STDLIB_026}
 *   @traces_to{LLRQ_LIBC_MALLOC_HIGHEST_BIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_HIGHEST_BIT_01}: @p highest_bit() shall test the
 *   bits of @p value from bit 63 down, and return the index of the first one
 *   set.
 *   @traced_from{HLRQ_LIBC_MALLOC_HIGHEST_BIT_01}
 *
 * @design
 * 1. Set @p index to @p{63U}. @llrref{LLRQ_LIBC_MALLOC_HIGHEST_BIT_01}
 * 2. While @p{(value >> index) & 1U} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_MALLOC_HIGHEST_BIT_01}
 *    1. Decrement @p index.
 * 3. Return @p index. @llrref{LLRQ_LIBC_MALLOC_HIGHEST_BIT_01}
 *
 * @calls
 * None.
 */
static uint32_t highest_bit(size_t value)
{
    uint32_t index = 63U;

    while (((value >> index) & 1U) == 0U) {
        index--;
    }
    return index;
}

/**
 * @funcname mapping
 *
 * @description
 * Gives the class of a size: its first-level class, from its highest bit, and
 * its second-level class, from the MALLOC_SL_LOG2 bits after it; the sizes
 * below MALLOC_SMALL are in the first-level class 0, one second-level class for
 * each multiple of MALLOC_ALIGN.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size, a multiple of MALLOC_ALIGN, below 2 to the
 *   power 32.}
 * @row{fl, uint32_t *, [out] Where the first-level class is stored.}
 * @row{sl, uint32_t *, [out] Where the second-level class is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{msb, uint32_t, The index of the highest bit of size}
 * @row{shift, uint32_t, The shift that brings the bits after it down}
 * @row{bits, uint32_t, The highest bit and the bits after it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_MAPPING_01}: If @p size is less than
 *   @p{MALLOC_SMALL}, @p mapping() shall store 0 at @p{*fl} and @p size divided
 *   by @p{MALLOC_ALIGN} at @p{*sl}.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_MAPPING_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_MAPPING_02}: If @p size is greater than or equal to
 *   @p{MALLOC_SMALL}, @p mapping() shall store at @p{*fl} the index of its
 *   highest bit minus @p{MALLOC_FL_SHIFT} plus 1, and at @p{*sl} the
 *   @p{MALLOC_SL_LOG2} bits of @p size after its highest bit.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_MAPPING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_MAPPING_01}: If @p size is less than
 *   @p{MALLOC_SMALL}, @p mapping() shall store 0 at @p{*fl} and
 *   @p{size / MALLOC_ALIGN} at @p{*sl}.
 *   @traced_from{HLRQ_LIBC_MALLOC_MAPPING_01}
 * - @llrid{LLRQ_LIBC_MALLOC_MAPPING_02}: If @p size is greater than or equal to
 *   @p{MALLOC_SMALL}, @p mapping() shall call @p highest_bit() once with
 *   @p size, and store its result minus @p{MALLOC_FL_SHIFT} plus 1 at @p{*fl}
 *   and @p size shifted right by that result minus @p{MALLOC_SL_LOG2}, minus
 *   @p{MALLOC_SL_COUNT}, at @p{*sl}.
 *   @traced_from{HLRQ_LIBC_MALLOC_MAPPING_02}
 *
 * @design
 * 1. If @p size is less than @p{MALLOC_SMALL}:
 *    @llrref{LLRQ_LIBC_MALLOC_MAPPING_01}
 *    1. Set @p{*fl} to @p{0U}.
 *    2. Set @p{*sl} to @p{(uint32_t)(size / MALLOC_ALIGN)}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_MALLOC_MAPPING_02}
 *    1. Call @p highest_bit() with the argument @p size, and store the result
 *       in @p msb.
 *    2. Set @p{*fl} to @p{(msb - MALLOC_FL_SHIFT) + 1U}.
 *    3. Set @p shift to @p{msb - MALLOC_SL_LOG2}.
 *    4. Set @p bits to @p{(uint32_t)(size >> shift)}.
 *    5. Set @p{*sl} to @p{bits - MALLOC_SL_COUNT}.
 *
 * @calls
 * - highest_bit()
 */
static void mapping(size_t size, uint32_t *fl, uint32_t *sl)
{
    uint32_t msb;
    uint32_t shift;
    uint32_t bits;

    if (size < MALLOC_SMALL) {
        *fl = 0U;
        *sl = (uint32_t) (size / MALLOC_ALIGN);
    } else {
        msb = highest_bit(size);
        *fl = (msb - MALLOC_FL_SHIFT) + 1U;
        shift = msb - MALLOC_SL_LOG2;
        bits = (uint32_t) (size >> shift);
        *sl = bits - MALLOC_SL_COUNT;
    }
}

/**
 * @funcname round_up_class
 *
 * @description
 * Rounds a size up so that every block of the class of the result is at least
 * as large as the size: the search of a free block starts there.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size, a multiple of MALLOC_ALIGN.}
 * @endtable
 *
 * @return The size rounded up.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, size_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_ROUND_UP_CLASS_01}: If @p size is less than
 *   @p{MALLOC_SMALL}, @p round_up_class() shall return @p size.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_ROUND_UP_CLASS_02}: If @p size is greater than or
 *   equal to @p{MALLOC_SMALL}, @p round_up_class() shall return @p size plus
 *   the width of a second-level class of its first-level class, minus 1.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_01}: If @p size is less than
 *   @p{MALLOC_SMALL}, @p round_up_class() shall return @p size.
 *   @traced_from{HLRQ_LIBC_MALLOC_ROUND_UP_CLASS_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_02}: If @p size is greater than or
 *   equal to @p{MALLOC_SMALL}, @p round_up_class() shall call @p highest_bit()
 *   once with @p size and return @p size plus 2 to the power of its result
 *   minus @p{MALLOC_SL_LOG2}, minus 1.
 *   @traced_from{HLRQ_LIBC_MALLOC_ROUND_UP_CLASS_02}
 *
 * @design
 * 1. Set @p result to @p size. @llrref{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_01}
 * 2. If @p size is greater than or equal to @p{MALLOC_SMALL}:
 *    @llrref{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_02}
 *    1. Call @p highest_bit() with the argument @p size, and set @p result to
 *       @p size plus @p{(size_t)1U} shifted left by the result minus
 *       @p{MALLOC_SL_LOG2}, minus @p{1U}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_01},
 *    @llrref{LLRQ_LIBC_MALLOC_ROUND_UP_CLASS_02}
 *
 * @calls
 * - highest_bit()
 */
static size_t round_up_class(size_t size)
{
    size_t result = size;

    if (size >= MALLOC_SMALL) {
        result = (size + ((size_t) 1U << (highest_bit(size) - MALLOC_SL_LOG2)))
                 - 1U;
    }
    return result;
}

/**
 * @funcname block_at
 *
 * @description
 * Gives a pointer to the block at an address of the arena.
 *
 * @params
 * @table
 * @row{address, uintptr_t, [in] The address of the block.}
 * @endtable
 *
 * @return The block.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_BLOCK_AT_01}: @p block_at() shall return a pointer
 *   to the block at @p address.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_BLOCK_AT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_BLOCK_AT_01}: @p block_at() shall return @p address
 *   converted to a pointer to @p{malloc_block_t}.
 *   @traced_from{HLRQ_LIBC_MALLOC_BLOCK_AT_01}
 *
 * @design
 * 1. Return @p{(malloc_block_t *)address}.
 *    @llrref{LLRQ_LIBC_MALLOC_BLOCK_AT_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the blocks lie in the raw memory of the
 * heap, at addresses computed in bytes; this function converts between an
 * address and a pointer to a block, the only place that does.
 */
static malloc_block_t *block_at(uintptr_t address)
{
    return (malloc_block_t *) address;
}

/**
 * @funcname address_of
 *
 * @description
 * Gives the address of a block.
 *
 * @params
 * @table
 * @row{block, const malloc_block_t *, [in] The block.}
 * @endtable
 *
 * @return Its address.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_ADDRESS_OF_01}: @p address_of() shall return the
 *   address of @p block.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ADDRESS_OF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_ADDRESS_OF_01}: @p address_of() shall return
 *   @p block converted to @p{uintptr_t}.
 *   @traced_from{HLRQ_LIBC_MALLOC_ADDRESS_OF_01}
 *
 * @design
 * 1. Return @p{(uintptr_t)block}. @llrref{LLRQ_LIBC_MALLOC_ADDRESS_OF_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the blocks lie in the raw memory of the
 * heap, at addresses computed in bytes; this function converts between an
 * address and a pointer to a block, the only place that does.
 */
static uintptr_t address_of(const malloc_block_t *block)
{
    return (uintptr_t) block;
}

/**
 * @funcname size_of
 *
 * @description
 * Gives the size of the memory of a block, without its flag.
 *
 * @params
 * @table
 * @row{block, const malloc_block_t *, [in] The block.}
 * @endtable
 *
 * @return The size of its memory in bytes.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_SIZE_OF_01}: @p size_of() shall return the size of
 *   the memory of @p block in bytes.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_SIZE_OF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_SIZE_OF_01}: @p size_of() shall return
 *   @p{block->size} with the bit @p{MALLOC_FREE} cleared.
 *   @traced_from{HLRQ_LIBC_MALLOC_SIZE_OF_01}
 *
 * @design
 * 1. Return @p{block->size & ~(size_t)MALLOC_FREE}.
 *    @llrref{LLRQ_LIBC_MALLOC_SIZE_OF_01}
 *
 * @calls
 * None.
 */
static size_t size_of(const malloc_block_t *block)
{
    return block->size & ~(size_t) MALLOC_FREE;
}

/**
 * @funcname is_free
 *
 * @description
 * Tells whether a block is free.
 *
 * @params
 * @table
 * @row{block, const malloc_block_t *, [in] The block.}
 * @endtable
 *
 * @return true if it is free, false if it is used.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_IS_FREE_01}: If @p block is free, @p is_free()
 *   shall return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_IS_FREE_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_IS_FREE_02}: If @p block is used, @p is_free()
 *   shall return @p false.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_IS_FREE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_IS_FREE_01}: If the bit @p{MALLOC_FREE} of
 *   @p{block->size} is set, @p is_free() shall return @p true.
 *   @traced_from{HLRQ_LIBC_MALLOC_IS_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_IS_FREE_02}: If the bit @p{MALLOC_FREE} of
 *   @p{block->size} is not set, @p is_free() shall return @p false.
 *   @traced_from{HLRQ_LIBC_MALLOC_IS_FREE_02}
 *
 * @design
 * 1. Return @p true if @p{block->size & MALLOC_FREE} is not equal to @p{0U},
 *    otherwise @p false. @llrref{LLRQ_LIBC_MALLOC_IS_FREE_01},
 *    @llrref{LLRQ_LIBC_MALLOC_IS_FREE_02}
 *
 * @calls
 * None.
 */
static bool is_free(const malloc_block_t *block)
{
    return (block->size & (size_t) MALLOC_FREE) != 0U;
}

/**
 * @funcname next_block
 *
 * @description
 * Gives the block that follows a block in the arena.
 *
 * @params
 * @table
 * @row{block, const malloc_block_t *, [in] The block, not the end block.}
 * @endtable
 *
 * @return The next block.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_NEXT_BLOCK_01}: @p next_block() shall return a
 *   pointer to the block that follows @p block in the arena.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_NEXT_BLOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_NEXT_BLOCK_01}: @p next_block() shall return the
 *   block at the address of @p block plus @p{MALLOC_HEADER} plus the size of
 *   its memory, calling @p block_at(), @p address_of() and @p size_of() once
 *   each.
 *   @traced_from{HLRQ_LIBC_MALLOC_NEXT_BLOCK_01}
 *
 * @design
 * 1. Call @p block_at() with the result of @p address_of() for @p block plus
 *    @p{MALLOC_HEADER} plus the result of @p size_of() for @p block, and return
 *    its result. @llrref{LLRQ_LIBC_MALLOC_NEXT_BLOCK_01}
 *
 * @calls
 * - block_at()
 * - address_of()
 * - size_of()
 */
static malloc_block_t *next_block(const malloc_block_t *block)
{
    return block_at(address_of(block) + MALLOC_HEADER + size_of(block));
}

/**
 * @funcname find_free
 *
 * @description
 * Finds a free block of a class or of a larger one, with the bitmaps, without
 * walking a free list: in the classes of the first-level class fl from the
 * second-level class sl up, then in the lowest larger first-level class that
 * has one.
 *
 * @params
 * @table
 * @row{fl, uint32_t, [in] The first-level class.}
 * @row{sl, uint32_t, [in] The second-level class.}
 * @endtable
 *
 * @return The first block of the free list of the class found, or NULL.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, uint32_t, The first-level class searched}
 * @row{sl_map, uint32_t, The second-level classes that have a free block}
 * @row{fl_map, uint32_t, The first-level classes above fl that have one}
 * @row{block, malloc_block_t *, The block found}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_FIND_FREE_01}: If a class (@p fl, s) with s greater
 *   than or equal to @p sl, or a class of a first-level class greater than
 *   @p fl, has a free block, @p find_free() shall return the first block of the
 *   free list of the lowest such class, those of @p fl first.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_FIND_FREE_01, LLRQ_LIBC_MALLOC_FIND_FREE_02,
 *     LLRQ_LIBC_MALLOC_FIND_FREE_03}
 * - @hlrid{HLRQ_LIBC_MALLOC_FIND_FREE_02}: If no such class has a free block,
 *   @p find_free() shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_FIND_FREE_01, LLRQ_LIBC_MALLOC_FIND_FREE_02,
 *     LLRQ_LIBC_MALLOC_FIND_FREE_04}
 * - @hlrid{HLRQ_LIBC_MALLOC_FIND_FREE_03}: @p find_free() shall find the class
 *   with at most two searches of a bitmap, whatever the number of free blocks.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023, SRQ_LIBC_STDLIB_026}
 *   @traces_to{LLRQ_LIBC_MALLOC_FIND_FREE_01, LLRQ_LIBC_MALLOC_FIND_FREE_02,
 *     LLRQ_LIBC_MALLOC_FIND_FREE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_FIND_FREE_01}: @p find_free() shall take the bits
 *   of @p{state.sl_bitmap[fl]} from bit @p sl up.
 *   @traced_from{HLRQ_LIBC_MALLOC_FIND_FREE_01, HLRQ_LIBC_MALLOC_FIND_FREE_02,
 *     HLRQ_LIBC_MALLOC_FIND_FREE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_FIND_FREE_02}: If those bits are 0 and
 *   @p{state.fl_bitmap} has a bit set above bit @p fl, @p find_free() shall
 *   call @p lowest_bit() once with the bits above bit @p fl and take the bits
 *   of the element of @p{state.sl_bitmap} at its result.
 *   @traced_from{HLRQ_LIBC_MALLOC_FIND_FREE_01, HLRQ_LIBC_MALLOC_FIND_FREE_02,
 *     HLRQ_LIBC_MALLOC_FIND_FREE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_FIND_FREE_03}: If the bits taken are not 0,
 *   @p find_free() shall return the element of @p{state.free_lists} at the
 *   first-level class taken and the result of @p lowest_bit() for those bits.
 *   @traced_from{HLRQ_LIBC_MALLOC_FIND_FREE_01, HLRQ_LIBC_MALLOC_FIND_FREE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_FIND_FREE_04}: If the bits taken are 0,
 *   @p find_free() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_FIND_FREE_02}
 *
 * @design
 * 1. Set @p first to @p fl. @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_01}
 * 2. Set @p sl_map to @p{state.sl_bitmap[fl] & (~0U << sl)}.
 *    @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_01}
 * 3. Set @p block to @p NULL. @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_04}
 * 4. If @p sl_map is equal to @p{0U}: @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_02}
 *    1. Set @p fl_map to @p{state.fl_bitmap & (~0U << (fl + 1U))}.
 *    2. If @p fl_map is not equal to @p{0U}:
 *       1. Call @p lowest_bit() with the argument @p fl_map, and store the
 *          result in @p first.
 *       2. Set @p sl_map to @p{state.sl_bitmap[first]}.
 * 5. If @p sl_map is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_03}
 *    1. Call @p lowest_bit() with the argument @p sl_map, and set @p block to
 *       the element of @p{state.free_lists[first]} at the result.
 * 6. Return @p block. @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_03},
 *    @llrref{LLRQ_LIBC_MALLOC_FIND_FREE_04}
 *
 * @calls
 * - lowest_bit()
 */
static malloc_block_t *find_free(uint32_t fl, uint32_t sl)
{
    uint32_t first = fl;
    uint32_t sl_map = state.sl_bitmap[fl] & (~0U << sl);
    uint32_t fl_map;
    malloc_block_t *block = NULL;

    if (sl_map == 0U) {
        fl_map = state.fl_bitmap & (~0U << (fl + 1U));
        if (fl_map != 0U) {
            first = lowest_bit(fl_map);
            sl_map = state.sl_bitmap[first];
        }
    }
    if (sl_map != 0U) {
        block = state.free_lists[first][lowest_bit(sl_map)];
    }
    return block;
}

/**
 * @funcname insert_free
 *
 * @description
 * Puts a free block at the head of the free list of its class and sets the bits
 * of the class in the bitmaps.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The free block.}
 * @endtable
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{fl, uint32_t, The first-level class of the block}
 * @row{sl, uint32_t, Its second-level class}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_INSERT_FREE_01}: @p insert_free() shall put
 *   @p block at the head of the free list of the class of its size, and set the
 *   bit of that class in @p{state.sl_bitmap} and the bit of its first-level
 *   class in @p{state.fl_bitmap}.
 *   @traced_from{SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_020, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_INSERT_FREE_01,
 *     LLRQ_LIBC_MALLOC_INSERT_FREE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_INSERT_FREE_01}: @p insert_free() shall call
 *   @p mapping() once with the size of @p block, set @p{block->prev_free} to
 *   @p NULL and @p{block->next_free} to the head of the free list of the class,
 *   set the head to @p block, and set the bit @p sl of @p{state.sl_bitmap[fl]}
 *   and the bit @p fl of @p{state.fl_bitmap}.
 *   @traced_from{HLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_INSERT_FREE_02}: If and only if the free list of
 *   the class had a first block, @p insert_free() shall set its @p prev_free to
 *   @p block.
 *   @traced_from{HLRQ_LIBC_MALLOC_INSERT_FREE_01}
 *
 * @design
 * 1. Set @p fl to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 2. Set @p sl to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 3. Call @p mapping() with the arguments the result of @p size_of() for
 *    @p block, @p{&fl} and @p{&sl}. @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 4. Set @p{block->prev_free} to @p NULL.
 *    @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 5. Set @p{block->next_free} to @p{state.free_lists[fl][sl]}.
 *    @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 6. If @p{block->next_free} is not @p NULL:
 *    @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_02}
 *    1. Set @p{block->next_free->prev_free} to @p block.
 * 7. Set @p{state.free_lists[fl][sl]} to @p block.
 *    @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 8. Set the bits @p{1U << fl} in @p{state.fl_bitmap}.
 *    @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 * 9. Set the bits @p{1U << sl} in @p{state.sl_bitmap[fl]}.
 *    @llrref{LLRQ_LIBC_MALLOC_INSERT_FREE_01}
 *
 * @calls
 * - mapping()
 * - size_of()
 */
static void insert_free(malloc_block_t *block)
{
    uint32_t fl = 0U;
    uint32_t sl = 0U;

    mapping(size_of(block), &fl, &sl);
    block->prev_free = NULL;
    block->next_free = state.free_lists[fl][sl];
    if (block->next_free != NULL) {
        block->next_free->prev_free = block;
    }
    state.free_lists[fl][sl] = block;
    state.fl_bitmap |= 1U << fl;
    state.sl_bitmap[fl] |= 1U << sl;
}

/**
 * @funcname remove_free
 *
 * @description
 * Takes a free block out of the free list of its class, and clears the bits of
 * the class in the bitmaps if it has no free block left.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The free block.}
 * @endtable
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{fl, uint32_t, The first-level class of the block}
 * @row{sl, uint32_t, Its second-level class}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_REMOVE_FREE_01}: @p remove_free() shall take
 *   @p block out of the free list of the class of its size.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_REMOVE_FREE_01,
 *     LLRQ_LIBC_MALLOC_REMOVE_FREE_02, LLRQ_LIBC_MALLOC_REMOVE_FREE_03,
 *     LLRQ_LIBC_MALLOC_REMOVE_FREE_04}
 * - @hlrid{HLRQ_LIBC_MALLOC_REMOVE_FREE_02}: If the free list of the class of
 *   @p block becomes empty, @p remove_free() shall clear the bit of the class
 *   in @p{state.sl_bitmap}, and the bit of its first-level class in
 *   @p{state.fl_bitmap} if no class of that first-level class has a free block
 *   left.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_REMOVE_FREE_05,
 *     LLRQ_LIBC_MALLOC_REMOVE_FREE_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_REMOVE_FREE_01}: @p remove_free() shall call
 *   @p mapping() once with the size of @p block.
 *   @traced_from{HLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_REMOVE_FREE_02}: If @p{block->prev_free} is not
 *   @p NULL, @p remove_free() shall set its @p next_free to
 *   @p{block->next_free}.
 *   @traced_from{HLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_REMOVE_FREE_03}: If @p{block->prev_free} is
 *   @p NULL, @p remove_free() shall set the head of the free list of the class
 *   to @p{block->next_free}.
 *   @traced_from{HLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_REMOVE_FREE_04}: If and only if
 *   @p{block->next_free} is not @p NULL, @p remove_free() shall set its
 *   @p prev_free to @p{block->prev_free}.
 *   @traced_from{HLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_REMOVE_FREE_05}: If and only if the head of the
 *   free list of the class is then @p NULL, @p remove_free() shall clear the
 *   bit @p sl of @p{state.sl_bitmap[fl]}.
 *   @traced_from{HLRQ_LIBC_MALLOC_REMOVE_FREE_02}
 * - @llrid{LLRQ_LIBC_MALLOC_REMOVE_FREE_06}: If and only if that list is empty
 *   and @p{state.sl_bitmap[fl]} is then 0, @p remove_free() shall clear the bit
 *   @p fl of @p{state.fl_bitmap}.
 *   @traced_from{HLRQ_LIBC_MALLOC_REMOVE_FREE_02}
 *
 * @design
 * 1. Set @p fl to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * 2. Set @p sl to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * 3. Call @p mapping() with the arguments the result of @p size_of() for
 *    @p block, @p{&fl} and @p{&sl}. @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_01}
 * 4. If @p{block->prev_free} is not @p NULL:
 *    @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_02}
 *    1. Set @p{block->prev_free->next_free} to @p{block->next_free}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_03}
 *    1. Set @p{state.free_lists[fl][sl]} to @p{block->next_free}.
 * 6. If @p{block->next_free} is not @p NULL:
 *    @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_04}
 *    1. Set @p{block->next_free->prev_free} to @p{block->prev_free}.
 * 7. If @p{state.free_lists[fl][sl]} is @p NULL:
 *    @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_05}
 *    1. Keep only the bits @p{~(1U << sl)} of @p{state.sl_bitmap[fl]}.
 *    2. If @p{state.sl_bitmap[fl]} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_MALLOC_REMOVE_FREE_06}
 *       1. Keep only the bits @p{~(1U << fl)} of @p{state.fl_bitmap}.
 *
 * @calls
 * - mapping()
 * - size_of()
 */
static void remove_free(malloc_block_t *block)
{
    uint32_t fl = 0U;
    uint32_t sl = 0U;

    mapping(size_of(block), &fl, &sl);
    if (block->prev_free != NULL) {
        block->prev_free->next_free = block->next_free;
    } else {
        state.free_lists[fl][sl] = block->next_free;
    }
    if (block->next_free != NULL) {
        block->next_free->prev_free = block->prev_free;
    }
    if (state.free_lists[fl][sl] == NULL) {
        state.sl_bitmap[fl] &= ~(1U << sl);
        if (state.sl_bitmap[fl] == 0U) {
            state.fl_bitmap &= ~(1U << fl);
        }
    }
}

/**
 * @funcname release
 *
 * @description
 * Makes a block free: merges it with the block after it and with the block
 * before it if they are free, so that no two free blocks are next to each
 * other, and puts the result in its free list.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The used block.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{merged, malloc_block_t *, The free block made}
 * @row{next, malloc_block_t *, The block after block}
 * @row{prev, malloc_block_t *, The block before block, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_RELEASE_01}: @p release() shall make the memory of
 *   @p block free, merged with the block after it if that one is free and with
 *   the block before it if that one is free, and put the free block made in the
 *   free list of its class.
 *   @traced_from{SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_020, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_RELEASE_01, LLRQ_LIBC_MALLOC_RELEASE_02,
 *     LLRQ_LIBC_MALLOC_RELEASE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_RELEASE_01}: If and only if @p is_free() returns
 *   @p true for the block after @p block, @p release() shall call
 *   @p remove_free() once with that block, add its header and memory to the
 *   size of @p block, and set the @p prev_phys of the block after them to
 *   @p block.
 *   @traced_from{HLRQ_LIBC_MALLOC_RELEASE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_RELEASE_02}: If and only if @p{block->prev_phys} is
 *   not @p NULL and @p is_free() returns @p true for it, @p release() shall
 *   call @p remove_free() once with that block, add the header and the memory
 *   of @p block to its size, set the @p prev_phys of the block after them to
 *   it, and take it as the block made.
 *   @traced_from{HLRQ_LIBC_MALLOC_RELEASE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_RELEASE_03}: @p release() shall set the bit
 *   @p{MALLOC_FREE} in the size of the block made and call @p insert_free()
 *   once with it.
 *   @traced_from{HLRQ_LIBC_MALLOC_RELEASE_01}
 *
 * @design
 * 1. Set @p merged to @p block. @llrref{LLRQ_LIBC_MALLOC_RELEASE_03}
 * 2. Call @p next_block() with the argument @p block, and store the result in
 *    @p next. @llrref{LLRQ_LIBC_MALLOC_RELEASE_01}
 * 3. Set @p prev to @p{block->prev_phys}. @llrref{LLRQ_LIBC_MALLOC_RELEASE_02}
 * 4. If the result of @p is_free() for @p next is true:
 *    @llrref{LLRQ_LIBC_MALLOC_RELEASE_01}
 *    1. Call @p remove_free() with the argument @p next.
 *    2. Set @p{merged->size} to the result of @p size_of() for @p merged plus
 *       @p{MALLOC_HEADER} plus its result for @p next.
 *    3. Set the @p prev_phys of the result of @p next_block() for @p merged to
 *       @p merged.
 * 5. If @p prev is not @p NULL and the result of @p is_free() for @p prev is
 *    true: @llrref{LLRQ_LIBC_MALLOC_RELEASE_02}
 *    1. Call @p remove_free() with the argument @p prev.
 *    2. Set @p{prev->size} to the result of @p size_of() for @p prev plus
 *       @p{MALLOC_HEADER} plus its result for @p merged.
 *    3. Set the @p prev_phys of the result of @p next_block() for @p prev to
 *       @p prev.
 *    4. Set @p merged to @p prev.
 * 6. Set @p{merged->size} to the result of @p size_of() for @p merged with the
 *    bits @p{MALLOC_FREE} set. @llrref{LLRQ_LIBC_MALLOC_RELEASE_03}
 * 7. Call @p insert_free() with the argument @p merged.
 *    @llrref{LLRQ_LIBC_MALLOC_RELEASE_03}
 *
 * @calls
 * - next_block()
 * - is_free()
 * - remove_free()
 * - size_of()
 * - insert_free()
 */
static void release(malloc_block_t *block)
{
    malloc_block_t *merged = block;
    malloc_block_t *next = next_block(block);
    malloc_block_t *prev = block->prev_phys;

    if (is_free(next)) {
        remove_free(next);
        merged->size = size_of(merged) + MALLOC_HEADER + size_of(next);
        next_block(merged)->prev_phys = merged;
    }
    if ((prev != NULL) && is_free(prev)) {
        remove_free(prev);
        prev->size = size_of(prev) + MALLOC_HEADER + size_of(merged);
        next_block(prev)->prev_phys = prev;
        merged = prev;
    }
    merged->size = size_of(merged) | MALLOC_FREE;
    insert_free(merged);
}

/**
 * @funcname split
 *
 * @description
 * Cuts a used block to a size, if the rest is large enough for a block, and
 * releases the rest as a free block.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The used block.}
 * @row{size, size_t, [in] The size to keep, a multiple of MALLOC_ALIGN not
 *   greater than the size of the block.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rest, malloc_block_t *, The block of the rest}
 * @row{total, size_t, The size of the memory of block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_SPLIT_01}: If the memory of @p block is larger than
 *   @p size by @p{MALLOC_HEADER} plus @p{MALLOC_MIN} or more, @p split() shall
 *   cut @p block to @p size and release the rest as a free block.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_SPLIT_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_SPLIT_02}: If the memory of @p block is larger than
 *   @p size by less than @p{MALLOC_HEADER} plus @p{MALLOC_MIN}, @p split()
 *   shall leave @p block as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_SPLIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_SPLIT_01}: If the size of the memory of @p block
 *   minus @p size is greater than or equal to @p{MALLOC_HEADER} plus
 *   @p{MALLOC_MIN}, @p split() shall make a block at the address of the memory
 *   of @p block plus @p size, of the size of the rest minus @p{MALLOC_HEADER},
 *   after @p block, set the size of @p block to @p size, and call @p release()
 *   once with the new block.
 *   @traced_from{HLRQ_LIBC_MALLOC_SPLIT_01}
 * - @llrid{LLRQ_LIBC_MALLOC_SPLIT_02}: If the size of the memory of @p block
 *   minus @p size is less than @p{MALLOC_HEADER} plus @p{MALLOC_MIN},
 *   @p split() shall change nothing.
 *   @traced_from{HLRQ_LIBC_MALLOC_SPLIT_02}
 *
 * @design
 * 1. Call @p size_of() with the argument @p block, and store the result in
 *    @p total. @llrref{LLRQ_LIBC_MALLOC_SPLIT_01},
 *    @llrref{LLRQ_LIBC_MALLOC_SPLIT_02}
 * 2. If @p{total - size} is greater than or equal to
 *    @p{MALLOC_HEADER + MALLOC_MIN}: @llrref{LLRQ_LIBC_MALLOC_SPLIT_01},
 *    @llrref{LLRQ_LIBC_MALLOC_SPLIT_02}
 *    1. Set @p rest to the result of @p block_at() for the result of
 *       @p address_of() for @p block plus @p{MALLOC_HEADER + size}.
 *    2. Set @p{rest->size} to @p{total - size - MALLOC_HEADER}.
 *    3. Set @p{rest->prev_phys} to @p block.
 *    4. Set @p{block->size} to @p size.
 *    5. Set the @p prev_phys of the result of @p next_block() for @p rest to
 *       @p rest.
 *    6. Call @p release() with the argument @p rest.
 *
 * @calls
 * - size_of()
 * - block_at()
 * - address_of()
 * - next_block()
 * - release()
 */
static void split(malloc_block_t *block, size_t size)
{
    malloc_block_t *rest;
    size_t total = size_of(block);

    if ((total - size) >= (MALLOC_HEADER + MALLOC_MIN)) {
        rest = block_at(address_of(block) + MALLOC_HEADER + size);
        rest->size = total - size - MALLOC_HEADER;
        rest->prev_phys = block;
        block->size = size;
        next_block(rest)->prev_phys = rest;
        release(rest);
    }
}

/**
 * @funcname take
 *
 * @description
 * Allocates a free block: takes it out of its free list, marks it used and cuts
 * it to a size.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The free block.}
 * @row{size, size_t, [in] The size to allocate, not greater than the size of
 *   the block.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_TAKE_01}: @p take() shall take @p block out of its
 *   free list, mark it used and cut it to @p size, releasing the rest if it is
 *   large enough for a block.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_TAKE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_TAKE_01}: @p take() shall call @p remove_free()
 *   once with @p block, clear the bit @p{MALLOC_FREE} of its size, and call
 *   @p split() once with @p block and @p size.
 *   @traced_from{HLRQ_LIBC_MALLOC_TAKE_01}
 *
 * @design
 * 1. Call @p remove_free() with the argument @p block.
 *    @llrref{LLRQ_LIBC_MALLOC_TAKE_01}
 * 2. Set @p{block->size} to the result of @p size_of() for @p block.
 *    @llrref{LLRQ_LIBC_MALLOC_TAKE_01}
 * 3. Call @p split() with the arguments @p block and @p size.
 *    @llrref{LLRQ_LIBC_MALLOC_TAKE_01}
 *
 * @calls
 * - remove_free()
 * - size_of()
 * - split()
 */
static void take(malloc_block_t *block, size_t size)
{
    remove_free(block);
    block->size = size_of(block);
    split(block, size);
}

/**
 * @funcname open_arena
 *
 * @description
 * Makes the arena at the first allocation: an end block of size 0 at the end of
 * the heap aligned down to MALLOC_ALIGN, never free; with no heap, or no room
 * for it above the memory that smalloc() gave, there is no arena and the
 * allocation fails.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @row{heap_limit, char *, The lowest address of the arena, the limit of
 *   smalloc()}
 * @row{heap_current, char *, The end of the memory that smalloc() gave}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (the bounds of the heap)}
 * @endtable
 *
 * @locals
 * @table
 * @row{top, uintptr_t, The end of the heap aligned down to MALLOC_ALIGN}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_OPEN_ARENA_01}: If the partition has a heap whose
 *   end, aligned down to @p{MALLOC_ALIGN}, leaves room for a header after
 *   @p{heap_current}, @p open_arena() shall make the arena an end block of size
 *   0 at that end, never free, and set @p{heap_limit} to it.
 *   @traced_from{SRQ_LIBC_STDLIB_024}
 *   @traces_to{LLRQ_LIBC_MALLOC_OPEN_ARENA_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_OPEN_ARENA_02}: If the partition has no heap, or no
 *   room for that end block, @p open_arena() shall leave no arena and
 *   @p{heap_limit} as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_024}
 *   @traces_to{LLRQ_LIBC_MALLOC_OPEN_ARENA_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_OPEN_ARENA_01}: If @p{kshd.heap_start} is not
 *   @p NULL and @p{kshd.heap_end} with its low bits below @p{MALLOC_ALIGN}
 *   cleared, minus @p{MALLOC_HEADER}, is greater than or equal to
 *   @p{heap_current}, @p open_arena() shall make a block of size 0 with
 *   @p prev_phys @p NULL at that address, and set @p{state.sentinel},
 *   @p{state.first} and @p{heap_limit} to it.
 *   @traced_from{HLRQ_LIBC_MALLOC_OPEN_ARENA_01}
 * - @llrid{LLRQ_LIBC_MALLOC_OPEN_ARENA_02}: If @p{kshd.heap_start} is @p NULL,
 *   or that address is less than @p{heap_current}, @p open_arena() shall make
 *   no block.
 *   @traced_from{HLRQ_LIBC_MALLOC_OPEN_ARENA_02}
 *
 * @design
 * 1. If @p{kshd.heap_start} is not @p NULL:
 *    @llrref{LLRQ_LIBC_MALLOC_OPEN_ARENA_01},
 *    @llrref{LLRQ_LIBC_MALLOC_OPEN_ARENA_02}
 *    1. Set @p top to
 *       @p{(uintptr_t)kshd.heap_end & ~(uintptr_t)(MALLOC_ALIGN - 1U)}.
 *    2. If @p{top - MALLOC_HEADER} is greater than or equal to
 *       @p{(uintptr_t)heap_current}: @llrref{LLRQ_LIBC_MALLOC_OPEN_ARENA_01}
 *       1. Call @p block_at() with the argument @p{top - MALLOC_HEADER}, and
 *          store the result in @p{state.sentinel}.
 *       2. Set @p{state.sentinel->prev_phys} to @p NULL.
 *       3. Set @p{state.sentinel->size} to @p{0U}.
 *       4. Set @p{state.first} to @p{state.sentinel}.
 *       5. Set @p{heap_limit} to @p{(char *)state.sentinel}.
 *
 * @calls
 * - block_at()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the end of the heap is aligned and
 * compared with heap_current as an integer.
 */
static void open_arena(void)
{
    uintptr_t top;

    if (kshd.heap_start != NULL) {
        top = (uintptr_t) kshd.heap_end & ~(uintptr_t) (MALLOC_ALIGN - 1U);
        if ((top - MALLOC_HEADER) >= (uintptr_t) heap_current) {
            state.sentinel = block_at(top - MALLOC_HEADER);
            state.sentinel->prev_phys = NULL;
            state.sentinel->size = 0U;
            state.first = state.sentinel;
            heap_limit = (char *) state.sentinel;
        }
    }
}

/**
 * @funcname grow
 *
 * @description
 * Adds a used block of a size at the bottom of the arena, taking the memory
 * from the room between the memory of smalloc() and the first block of the
 * arena; a first block that is free is merged into it, or taken if it is large
 * enough. The first call makes the arena (open_arena()).
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size of the memory of the block.}
 * @endtable
 *
 * @return The used block, or NULL if there is no arena or not enough room.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @row{heap_limit, char *, The lowest address of the arena, the limit of
 *   smalloc()}
 * @row{heap_current, char *, The end of the memory that smalloc() gave}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, malloc_block_t *, The first block of the arena}
 * @row{block, malloc_block_t *, The block to return}
 * @row{need, size_t, The number of bytes taken from the room}
 * @row{room, size_t, The bytes between heap_current and the first block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_GROW_01}: If the first block of the arena is free
 *   and its memory is @p size bytes or more, @p grow() shall return it, used
 *   and cut to @p size.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_GROW_01, LLRQ_LIBC_MALLOC_GROW_06}
 * - @hlrid{HLRQ_LIBC_MALLOC_GROW_02}: If the first block of the arena is used,
 *   or free with less than @p size bytes, and the room between @p{heap_current}
 *   and it holds the header and the memory of a block of @p size bytes (less
 *   the memory of the first block if it is free), @p grow() shall make that
 *   block, used, below the first block of the arena, which it absorbs if it is
 *   free, move @p{heap_limit} down to it and return it.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023, SRQ_LIBC_STDLIB_024}
 *   @traces_to{LLRQ_LIBC_MALLOC_GROW_02, LLRQ_LIBC_MALLOC_GROW_03,
 *     LLRQ_LIBC_MALLOC_GROW_04, LLRQ_LIBC_MALLOC_GROW_06}
 * - @hlrid{HLRQ_LIBC_MALLOC_GROW_03}: If there is still no arena after
 *   @p open_arena() (no heap, or no room for the end block), or the room
 *   between @p{heap_current} and the first block is too small, @p grow() shall
 *   return @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_GROW_02, LLRQ_LIBC_MALLOC_GROW_05,
 *     LLRQ_LIBC_MALLOC_GROW_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_GROW_01}: If @p{state.first} is not @p NULL,
 *   @p is_free() returns @p true for it and its size is greater than or equal
 *   to @p size, @p grow() shall call @p take() once with it and @p size, and
 *   return it.
 *   @traced_from{HLRQ_LIBC_MALLOC_GROW_01}
 * - @llrid{LLRQ_LIBC_MALLOC_GROW_02}: If @p{state.first} is not @p NULL and
 *   that is not so, @p grow() shall take as the room the address of
 *   @p{state.first} minus @p{heap_current}, and as the bytes needed @p size
 *   minus the size of @p{state.first} if it is free, and @p size plus
 *   @p{MALLOC_HEADER} if it is not.
 *   @traced_from{HLRQ_LIBC_MALLOC_GROW_02, HLRQ_LIBC_MALLOC_GROW_03}
 * - @llrid{LLRQ_LIBC_MALLOC_GROW_03}: If and only if the bytes needed are not
 *   greater than the room and @p{state.first} is free, @p grow() shall call
 *   @p remove_free() once with it.
 *   @traced_from{HLRQ_LIBC_MALLOC_GROW_02}
 * - @llrid{LLRQ_LIBC_MALLOC_GROW_04}: If the bytes needed are not greater than
 *   the room, @p grow() shall make a used block of @p size at the address of
 *   @p{state.first} minus the bytes needed, with @p prev_phys @p NULL, set the
 *   @p prev_phys of the block after it to it, set @p{state.first} and
 *   @p{heap_limit} to it, and return it.
 *   @traced_from{HLRQ_LIBC_MALLOC_GROW_02}
 * - @llrid{LLRQ_LIBC_MALLOC_GROW_05}: If @p{state.first} is @p NULL, or the
 *   bytes needed are greater than the room, @p grow() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_GROW_03}
 * - @llrid{LLRQ_LIBC_MALLOC_GROW_06}: If and only if @p{state.first} is @p NULL
 *   when it is called, @p grow() shall first call @p open_arena() once.
 *   @traced_from{HLRQ_LIBC_MALLOC_GROW_01, HLRQ_LIBC_MALLOC_GROW_02,
 *     HLRQ_LIBC_MALLOC_GROW_03}
 *
 * @design
 * 1. Set @p block to @p NULL. @llrref{LLRQ_LIBC_MALLOC_GROW_05}
 * 2. If @p{state.first} is equal to @p NULL: @llrref{LLRQ_LIBC_MALLOC_GROW_06}
 *    1. Call @p open_arena().
 * 3. Set @p first to @p{state.first}. @llrref{LLRQ_LIBC_MALLOC_GROW_01},
 *    @llrref{LLRQ_LIBC_MALLOC_GROW_02}
 * 4. If @p first is not @p NULL, the result of @p is_free() for @p first is
 *    true and the result of @p size_of() for @p first is greater than or equal
 *    to @p size: @llrref{LLRQ_LIBC_MALLOC_GROW_01}
 *    1. Call @p take() with the arguments @p first and @p size.
 *    2. Set @p block to @p first.
 * 5. Otherwise, if @p first is not @p NULL: @llrref{LLRQ_LIBC_MALLOC_GROW_02},
 *    @llrref{LLRQ_LIBC_MALLOC_GROW_03}, @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *    1. Set @p room to the result of @p address_of() for @p first minus
 *       @p{(uintptr_t)heap_current}.
 *    2. If the result of @p is_free() for @p first is true:
 *       1. Set @p need to @p size minus the result of @p size_of() for
 *          @p first.
 *    3. Otherwise:
 *       1. Set @p need to @p{size + MALLOC_HEADER}.
 *    4. If @p need is less than or equal to @p room:
 *       @llrref{LLRQ_LIBC_MALLOC_GROW_03}, @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *       1. If the result of @p is_free() for @p first is true:
 *          @llrref{LLRQ_LIBC_MALLOC_GROW_03}
 *          1. Call @p remove_free() with the argument @p first.
 *       2. Set @p block to the result of @p block_at() for the result of
 *          @p address_of() for @p first minus @p need.
 *          @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *       3. Set @p{block->prev_phys} to @p NULL.
 *          @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *       4. Set @p{block->size} to @p size. @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *       5. Set the @p prev_phys of the result of @p next_block() for @p block
 *          to @p block. @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *       6. Set @p{state.first} to @p block. @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 *       7. Set @p{heap_limit} to @p{(char *)block}.
 *          @llrref{LLRQ_LIBC_MALLOC_GROW_04}
 * 6. Return @p block. @llrref{LLRQ_LIBC_MALLOC_GROW_01},
 *    @llrref{LLRQ_LIBC_MALLOC_GROW_04}, @llrref{LLRQ_LIBC_MALLOC_GROW_05}
 *
 * @calls
 * - open_arena()
 * - is_free()
 * - size_of()
 * - take()
 * - address_of()
 * - remove_free()
 * - block_at()
 * - next_block()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the room of the heap is computed from the
 * addresses of heap_current and of the blocks, which are converted to
 * integers.
 */
static malloc_block_t *grow(size_t size)
{
    malloc_block_t *first;
    malloc_block_t *block = NULL;
    size_t need;
    size_t room;

    if (state.first == NULL) {
        open_arena();
    }
    first = state.first;
    if ((first != NULL) && is_free(first) && (size_of(first) >= size)) {
        take(first, size);
        block = first;
    } else if (first != NULL) {
        room = (size_t) (address_of(first) - (uintptr_t) heap_current);
        if (is_free(first)) {
            need = size - size_of(first);
        } else {
            need = size + MALLOC_HEADER;
        }
        if (need <= room) {
            if (is_free(first)) {
                remove_free(first);
            }
            block = block_at(address_of(first) - need);
            block->prev_phys = NULL;
            block->size = size;
            next_block(block)->prev_phys = block;
            state.first = block;
            heap_limit = (char *) block;
        }
    } else {
        /* No arena: no heap, or no room for it. */
    }
    return block;
}

/**
 * @funcname allocate
 *
 * @description
 * Allocates a used block of a size: a free block found by the classes (the
 * search rounded up, then the first block of the class of the size), cut to the
 * size, or a new block from the room of the heap. Its time doesn't depend on
 * the number of blocks: two searches of bitmaps and the head of one free list.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size, a multiple of MALLOC_ALIGN from MALLOC_MIN
 *   to MALLOC_MAX plus some alignment.}
 * @endtable
 *
 * @return The used block, or NULL if there is not enough memory.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{fl, uint32_t, The first-level class searched}
 * @row{sl, uint32_t, The second-level class searched}
 * @row{block, malloc_block_t *, The block found}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_ALLOCATE_01}: If a free block of @p size bytes or
 *   more is in a class from the class of @p size rounded up, or is the first
 *   block of the class of @p size, @p allocate() shall return it, used and cut
 *   to @p size.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALLOCATE_01, LLRQ_LIBC_MALLOC_ALLOCATE_02,
 *     LLRQ_LIBC_MALLOC_ALLOCATE_03}
 * - @hlrid{HLRQ_LIBC_MALLOC_ALLOCATE_02}: If no such free block is found,
 *   @p allocate() shall return the result of @p grow() for @p size.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALLOCATE_01, LLRQ_LIBC_MALLOC_ALLOCATE_02,
 *     LLRQ_LIBC_MALLOC_ALLOCATE_04}
 * - @hlrid{HLRQ_LIBC_MALLOC_ALLOCATE_03}: @p allocate() shall find the block in
 *   a time that doesn't depend on the number of blocks of the arena.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023, SRQ_LIBC_STDLIB_026}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALLOCATE_01, LLRQ_LIBC_MALLOC_ALLOCATE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_ALLOCATE_01}: @p allocate() shall call @p mapping()
 *   once with the result of @p round_up_class() for @p size and @p find_free()
 *   once with the class it gives.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALLOCATE_01, HLRQ_LIBC_MALLOC_ALLOCATE_02,
 *     HLRQ_LIBC_MALLOC_ALLOCATE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_ALLOCATE_02}: If @p find_free() returns @p NULL,
 *   @p allocate() shall call @p mapping() once with @p size and take the first
 *   block of the free list of that class if it is not @p NULL and its size is
 *   greater than or equal to @p size.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALLOCATE_01, HLRQ_LIBC_MALLOC_ALLOCATE_02,
 *     HLRQ_LIBC_MALLOC_ALLOCATE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_ALLOCATE_03}: If a block is found, @p allocate()
 *   shall call @p take() once with it and @p size, and return it.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALLOCATE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ALLOCATE_04}: If no block is found, @p allocate()
 *   shall call @p grow() once with @p size and return its result.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALLOCATE_02}
 *
 * @design
 * 1. Set @p fl to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_01}
 * 2. Set @p sl to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_01}
 * 3. Call @p mapping() with the arguments the result of @p round_up_class() for
 *    @p size, @p{&fl} and @p{&sl}. @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_01}
 * 4. Call @p find_free() with the arguments @p fl and @p sl, and store the
 *    result in @p block. @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_01}
 * 5. If @p block is @p NULL: @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_02}
 *    1. Call @p mapping() with the arguments @p size, @p{&fl} and @p{&sl}.
 *    2. Set @p block to @p{state.free_lists[fl][sl]}.
 *    3. If @p block is not @p NULL and the result of @p size_of() for @p block
 *       is less than @p size:
 *       1. Set @p block to @p NULL.
 * 6. If @p block is not @p NULL: @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_03}
 *    1. Call @p take() with the arguments @p block and @p size.
 * 7. Otherwise: @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_04}
 *    1. Call @p grow() with the argument @p size, and store the result in
 *       @p block.
 * 8. Return @p block. @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_03},
 *    @llrref{LLRQ_LIBC_MALLOC_ALLOCATE_04}
 *
 * @calls
 * - round_up_class()
 * - mapping()
 * - find_free()
 * - size_of()
 * - take()
 * - grow()
 */
static malloc_block_t *allocate(size_t size)
{
    uint32_t fl = 0U;
    uint32_t sl = 0U;
    malloc_block_t *block;

    mapping(round_up_class(size), &fl, &sl);
    block = find_free(fl, sl);
    if (block == NULL) {
        /* The first block of the class of size itself may be large enough. */
        mapping(size, &fl, &sl);
        block = state.free_lists[fl][sl];
        if ((block != NULL) && (size_of(block) < size)) {
            block = NULL;
        }
    }
    if (block != NULL) {
        take(block, size);
    } else {
        block = grow(size);
    }
    return block;
}

/**
 * @funcname adjust
 *
 * @description
 * Gives the size of the memory of the block for a request: the request rounded
 * up to a multiple of MALLOC_ALIGN, and at least MALLOC_MIN (a request of 0
 * gives the smallest block).
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size requested, not greater than MALLOC_MAX.}
 * @endtable
 *
 * @return The size of the block.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, size_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_ADJUST_01}: If @p size is less than or equal to
 *   @p{MALLOC_MIN}, @p adjust() shall return @p{MALLOC_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ADJUST_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_ADJUST_02}: If @p size is greater than
 *   @p{MALLOC_MIN}, @p adjust() shall return @p size rounded up to a multiple
 *   of @p{MALLOC_ALIGN}.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_020,
 *     SRQ_LIBC_STDLIB_021, SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ADJUST_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_ADJUST_01}: If @p size is less than or equal to
 *   @p{MALLOC_MIN}, @p adjust() shall return @p{MALLOC_MIN}.
 *   @traced_from{HLRQ_LIBC_MALLOC_ADJUST_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ADJUST_02}: If @p size is greater than
 *   @p{MALLOC_MIN}, @p adjust() shall return @p size plus @p{MALLOC_ALIGN}
 *   minus 1 with its low bits below @p{MALLOC_ALIGN} cleared.
 *   @traced_from{HLRQ_LIBC_MALLOC_ADJUST_02}
 *
 * @design
 * 1. Set @p result to @p{MALLOC_MIN}. @llrref{LLRQ_LIBC_MALLOC_ADJUST_01}
 * 2. If @p size is greater than @p{MALLOC_MIN}:
 *    @llrref{LLRQ_LIBC_MALLOC_ADJUST_02}
 *    1. Set @p result to
 *       @p{(size + (MALLOC_ALIGN - 1U)) & ~(size_t)(MALLOC_ALIGN - 1U)}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_MALLOC_ADJUST_01},
 *    @llrref{LLRQ_LIBC_MALLOC_ADJUST_02}
 *
 * @calls
 * None.
 */
static size_t adjust(size_t size)
{
    size_t result = MALLOC_MIN;

    if (size > MALLOC_MIN) {
        result = (size + (MALLOC_ALIGN - 1U)) & ~(size_t) (MALLOC_ALIGN - 1U);
    }
    return result;
}

/**
 * @funcname valid_block
 *
 * @description
 * Gives the used block whose memory a pointer points to, with the checks that
 * take a bounded time: the pointer is aligned, in the arena, its block is used
 * and linked to the blocks around it.
 *
 * @params
 * @table
 * @row{ptr, const void *, [in] The pointer.}
 * @endtable
 *
 * @return The block, or NULL if ptr is not the memory of a used block.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{bytes, const char *, ptr, as bytes}
 * @row{address, uintptr_t, The address of ptr}
 * @row{block, malloc_block_t *, The block to return}
 * @row{candidate, malloc_block_t *, The block that ptr would be the memory of}
 * @row{linked, bool, Whether the block before it leads to it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_VALID_BLOCK_01}: If @p ptr is the memory of a used
 *   block of the arena, @p valid_block() shall return that block.
 *   @traced_from{SRQ_LIBC_STDLIB_020, SRQ_LIBC_STDLIB_022}
 *   @traces_to{LLRQ_LIBC_MALLOC_VALID_BLOCK_01,
 *     LLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_VALID_BLOCK_02}: If @p ptr is not aligned to
 *   @p{MALLOC_ALIGN}, is outside the memory of the blocks of the arena, or is
 *   the memory of a free block or of no block, @p valid_block() shall return
 *   @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_020, SRQ_LIBC_STDLIB_022}
 *   @traces_to{LLRQ_LIBC_MALLOC_VALID_BLOCK_01,
 *     LLRQ_LIBC_MALLOC_VALID_BLOCK_02, LLRQ_LIBC_MALLOC_VALID_BLOCK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_VALID_BLOCK_01}: If @p{state.first} is not @p NULL,
 *   the address of @p ptr is a multiple of @p{MALLOC_ALIGN}, is greater than or
 *   equal to the address of @p{state.first} plus @p{MALLOC_HEADER} and is less
 *   than the address of @p{state.sentinel}, and the block at the address of
 *   @p ptr minus @p{MALLOC_HEADER} is used, its memory ends before
 *   @p{state.sentinel} and the block after it has it as its @p prev_phys,
 *   @p valid_block() shall take that block as the candidate.
 *   @traced_from{HLRQ_LIBC_MALLOC_VALID_BLOCK_01,
 *     HLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 * - @llrid{LLRQ_LIBC_MALLOC_VALID_BLOCK_02}: If the candidate's @p prev_phys is
 *   @p NULL and the candidate is @p{state.first}, or its @p prev_phys is not
 *   @p NULL and the block after its @p prev_phys is the candidate,
 *   @p valid_block() shall return the candidate.
 *   @traced_from{HLRQ_LIBC_MALLOC_VALID_BLOCK_01,
 *     HLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 * - @llrid{LLRQ_LIBC_MALLOC_VALID_BLOCK_03}: If any of these conditions fails,
 *   @p valid_block() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 *
 * @design
 * 1. Set @p bytes to @p ptr. @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_01}
 * 2. Set @p address to @p{(uintptr_t)bytes}.
 *    @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_01}
 * 3. Set @p block to @p NULL. @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_03}
 * 4. If @p{state.first} is not @p NULL, @p{address % MALLOC_ALIGN} is equal to
 *    @p{0U}, @p address is greater than or equal to the result of
 *    @p address_of() for @p{state.first} plus @p{MALLOC_HEADER}, and @p address
 *    is less than its result for @p{state.sentinel}:
 *    @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_01}
 *    1. Call @p block_at() with the argument @p{address - MALLOC_HEADER}, and
 *       store the result in @p candidate.
 *    2. If the result of @p is_free() for @p candidate is false, the result of
 *       @p size_of() for @p candidate is less than or equal to the result of
 *       @p address_of() for @p{state.sentinel} minus @p address, and the
 *       @p prev_phys of the result of @p next_block() for @p candidate is equal
 *       to @p candidate:
 *       1. If @p{candidate->prev_phys} is @p NULL:
 *          @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 *          1. Set @p linked to @p{candidate == state.first}.
 *       2. Otherwise: @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 *          1. Set @p linked to the result of @p next_block() for
 *             @p{candidate->prev_phys} being equal to @p candidate.
 *       3. If @p linked is true: @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_02}
 *          1. Set @p block to @p candidate.
 * 5. Return @p block. @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_02},
 *    @llrref{LLRQ_LIBC_MALLOC_VALID_BLOCK_03}
 *
 * @calls
 * - address_of()
 * - block_at()
 * - is_free()
 * - size_of()
 * - next_block()
 */
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.5 deviation: the checks of the pointer
 * are made on its address, an integer; the pointer to void that free() and
 * realloc() get is taken as a pointer to char for that.
 */
static malloc_block_t *valid_block(const void *ptr)
{
    const char *bytes = ptr;
    uintptr_t address = (uintptr_t) bytes;
    malloc_block_t *block = NULL;
    malloc_block_t *candidate;
    bool linked;

    if ((state.first != NULL) && ((address % MALLOC_ALIGN) == 0U) &&
        (address >= (address_of(state.first) + MALLOC_HEADER)) &&
        (address < address_of(state.sentinel))) {
        candidate = block_at(address - MALLOC_HEADER);
        if ((!is_free(candidate)) &&
            (size_of(candidate) <= (address_of(state.sentinel) - address)) &&
            (next_block(candidate)->prev_phys == candidate)) {
            if (candidate->prev_phys == NULL) {
                linked = (candidate == state.first);
            } else {
                linked = (next_block(candidate->prev_phys) == candidate);
            }
            if (linked) {
                block = candidate;
            }
        }
    }
    return block;
}

/**
 * @funcname bad_pointer
 *
 * @description
 * Reports to the health monitor that free() or realloc() was given memory that
 * malloc() didn't give, or memory already freed: an application error, whose
 * action the health monitor decides.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message, static const char[], The message of the error}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_BAD_POINTER_01}: @p bad_pointer() shall raise an
 *   application error with the message
 *   @p{"free() or realloc() of memory that malloc() didn't give"} to the health
 *   monitor of the partition.
 *   @traced_from{SRQ_LIBC_STDLIB_020, SRQ_LIBC_STDLIB_022}
 *   @traces_to{LLRQ_LIBC_MALLOC_BAD_POINTER_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_BAD_POINTER_01}: @p bad_pointer() shall call
 *   @p pok_error_raise_application_error() once with @p message and its length
 *   without its null byte.
 *   @traced_from{HLRQ_LIBC_MALLOC_BAD_POINTER_01}
 *
 * @design
 * 1. Call @p pok_error_raise_application_error() with the arguments @p message
 *    and @p{sizeof(message) - 1U}. @llrref{LLRQ_LIBC_MALLOC_BAD_POINTER_01}
 *
 * @calls
 * - pok_error_raise_application_error()
 */
static void bad_pointer(void)
{
    static const char message[] =
        "free() or realloc() of memory that malloc() didn't give";

    (void) pok_error_raise_application_error(message, sizeof(message) - 1U);
}

/**
 * @funcname resize
 *
 * @description
 * Changes the size of a used block in place: cuts it if the new size is not
 * larger, or absorbs the free block after it if together they are large enough.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The used block.}
 * @row{size, size_t, [in] The new size of its memory, a multiple of
 *   MALLOC_ALIGN.}
 * @endtable
 *
 * @return true if the block has the new size, false if it can't in place.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{done, bool, The value to return}
 * @row{next, malloc_block_t *, The block after block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_RESIZE_01}: If @p size is less than or equal to the
 *   size of @p block, @p resize() shall cut @p block to @p size, releasing the
 *   rest if it is large enough for a block, and return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_020}
 *   @traces_to{LLRQ_LIBC_MALLOC_RESIZE_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_RESIZE_02}: If @p size is greater than the size of
 *   @p block, and the block after it is free and their sizes with its header
 *   are @p size or more, @p resize() shall absorb it into @p block, cut
 *   @p block to @p size and return @p true.
 *   @traced_from{SRQ_LIBC_STDLIB_020}
 *   @traces_to{LLRQ_LIBC_MALLOC_RESIZE_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_RESIZE_03}: If neither is so, @p resize() shall
 *   return @p false, leaving @p block as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_020}
 *   @traces_to{LLRQ_LIBC_MALLOC_RESIZE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_RESIZE_01}: If @p size is less than or equal to the
 *   size of @p block, @p resize() shall call @p split() once with @p block and
 *   @p size and return @p true.
 *   @traced_from{HLRQ_LIBC_MALLOC_RESIZE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_RESIZE_02}: If @p size is greater than the size of
 *   @p block, @p is_free() returns @p true for the block after it, and the size
 *   of @p block plus @p{MALLOC_HEADER} plus the size of that block is greater
 *   than or equal to @p size, @p resize() shall call @p remove_free() once with
 *   that block, add its header and memory to @p block, set the @p prev_phys of
 *   the block after them to @p block, call @p split() once with @p block and
 *   @p size and return @p true.
 *   @traced_from{HLRQ_LIBC_MALLOC_RESIZE_02}
 * - @llrid{LLRQ_LIBC_MALLOC_RESIZE_03}: If @p size is greater than the size of
 *   @p block, and the block after it is used or too small, @p resize() shall
 *   return @p false.
 *   @traced_from{HLRQ_LIBC_MALLOC_RESIZE_03}
 *
 * @design
 * 1. Set @p done to @p false. @llrref{LLRQ_LIBC_MALLOC_RESIZE_03}
 * 2. Call @p next_block() with the argument @p block, and store the result in
 *    @p next. @llrref{LLRQ_LIBC_MALLOC_RESIZE_02}
 * 3. If @p size is less than or equal to the result of @p size_of() for
 *    @p block: @llrref{LLRQ_LIBC_MALLOC_RESIZE_01}
 *    1. Call @p split() with the arguments @p block and @p size.
 *    2. Set @p done to @p true.
 * 4. Otherwise, if the result of @p is_free() for @p next is true and the
 *    result of @p size_of() for @p block plus @p{MALLOC_HEADER} plus its result
 *    for @p next is greater than or equal to @p size:
 *    @llrref{LLRQ_LIBC_MALLOC_RESIZE_02}
 *    1. Call @p remove_free() with the argument @p next.
 *    2. Set @p{block->size} to the result of @p size_of() for @p block plus
 *       @p{MALLOC_HEADER} plus its result for @p next.
 *    3. Set the @p prev_phys of the result of @p next_block() for @p block to
 *       @p block.
 *    4. Call @p split() with the arguments @p block and @p size.
 *    5. Set @p done to @p true.
 * 5. Return @p done. @llrref{LLRQ_LIBC_MALLOC_RESIZE_01},
 *    @llrref{LLRQ_LIBC_MALLOC_RESIZE_02}, @llrref{LLRQ_LIBC_MALLOC_RESIZE_03}
 *
 * @calls
 * - next_block()
 * - size_of()
 * - split()
 * - is_free()
 * - remove_free()
 */
static bool resize(malloc_block_t *block, size_t size)
{
    bool done = false;
    malloc_block_t *next = next_block(block);

    if (size <= size_of(block)) {
        split(block, size);
        done = true;
    } else if (is_free(next) &&
               ((size_of(block) + MALLOC_HEADER + size_of(next)) >= size)) {
        remove_free(next);
        block->size = size_of(block) + MALLOC_HEADER + size_of(next);
        next_block(block)->prev_phys = block;
        split(block, size);
        done = true;
    } else {
        /* It doesn't fit in place. */
    }
    return done;
}

/**
 * @funcname align_block
 *
 * @description
 * Makes the block whose memory is aligned to an alignment inside a used block
 * large enough: the bytes before it, if any, become a free block (at least
 * MALLOC_HEADER plus MALLOC_MIN bytes, the alignment being moved up by one if
 * needed), and the block is cut to the size.
 *
 * @params
 * @table
 * @row{block, malloc_block_t *, [in,out] The used block, of the size plus the
 *   alignment plus MALLOC_HEADER plus MALLOC_MIN or more.}
 * @row{alignment, size_t, [in] The alignment, a power of 2 greater than
 *   MALLOC_ALIGN.}
 * @row{size, size_t, [in] The size of the memory, a multiple of MALLOC_ALIGN.}
 * @endtable
 *
 * @return The used block whose memory is aligned.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{memory, uintptr_t, The address of the memory of block}
 * @row{aligned, uintptr_t, The address of the aligned memory}
 * @row{result, malloc_block_t *, The block to return}
 * @row{front, malloc_block_t *, block, which keeps the bytes before the aligned
 *   memory}
 * @row{total, size_t, The size of the memory of block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}: @p align_block() shall return a
 *   used block of @p size bytes whose memory is aligned to @p alignment, cut
 *   from @p block, releasing the bytes before it, if any, and after it, if they
 *   are enough for a block, as free blocks.
 *   @traced_from{SRQ_LIBC_STDLIB_023}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_01,
 *     LLRQ_LIBC_MALLOC_ALIGN_BLOCK_02, LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03,
 *     LLRQ_LIBC_MALLOC_ALIGN_BLOCK_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}: @p align_block() shall take as the
 *   aligned memory the address of the memory of @p block rounded up to a
 *   multiple of @p alignment.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_02}: If the aligned memory is not the
 *   memory of @p block and is less than @p{MALLOC_HEADER} plus @p{MALLOC_MIN}
 *   bytes after it, @p align_block() shall add @p alignment to it.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}: If the aligned memory is not the
 *   memory of @p block, @p align_block() shall make a block whose memory is the
 *   aligned memory, of the rest of the size of @p block, after @p block, cut
 *   @p block to the bytes before it, set the @p prev_phys of the block after
 *   the new block to it, call @p release() once with @p block, and take the new
 *   block.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_04}: @p align_block() shall call
 *   @p split() once with the block taken and @p size, and return the block
 *   taken.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}
 *
 * @design
 * 1. Set @p memory to the result of @p address_of() for @p block plus
 *    @p{MALLOC_HEADER}. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}
 * 2. Set @p aligned to
 *    @p{(memory + (alignment - 1U)) & ~(uintptr_t)(alignment - 1U)}.
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_01}
 * 3. Set @p result to @p block. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_04}
 * 4. Set @p front to @p block. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 * 5. Call @p size_of() with the argument @p block, and store the result in
 *    @p total. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 * 6. If @p aligned is not equal to @p memory:
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_02},
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 *    1. If @p{aligned - memory} is less than @p{MALLOC_HEADER + MALLOC_MIN}:
 *       @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_02}
 *       1. Add @p alignment to @p aligned.
 *    2. Call @p block_at() with the argument @p{aligned - MALLOC_HEADER}, and
 *       store the result in @p result. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 *    3. Set @p{result->size} to @p total minus the result of @p address_of()
 *       for @p result minus its result for @p front.
 *       @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 *    4. Set @p{result->prev_phys} to @p front.
 *       @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 *    5. Set @p{front->size} to the result of @p address_of() for @p result
 *       minus its result for @p front, minus @p{MALLOC_HEADER}.
 *       @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 *    6. Set the @p prev_phys of the result of @p next_block() for @p result to
 *       @p result. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 *    7. Call @p release() with the argument @p front.
 *       @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_03}
 * 7. Call @p split() with the arguments @p result and @p size.
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_04}
 * 8. Return @p result. @llrref{LLRQ_LIBC_MALLOC_ALIGN_BLOCK_04}
 *
 * @calls
 * - address_of()
 * - size_of()
 * - block_at()
 * - next_block()
 * - release()
 * - split()
 */
static malloc_block_t *align_block(malloc_block_t *block, size_t alignment,
                                   size_t size)
{
    uintptr_t memory = address_of(block) + MALLOC_HEADER;
    uintptr_t aligned = (memory + (alignment - 1U)) &
                        ~(uintptr_t) (alignment - 1U);
    malloc_block_t *result = block;
    malloc_block_t *front = block;
    size_t total = size_of(block);

    if (aligned != memory) {
        if ((aligned - memory) < (MALLOC_HEADER + MALLOC_MIN)) {
            aligned += alignment;
        }
        result = block_at(aligned - MALLOC_HEADER);
        result->size = total - (address_of(result) - address_of(front));
        result->prev_phys = front;
        front->size = (address_of(result) - address_of(front)) -
                      MALLOC_HEADER;
        next_block(result)->prev_phys = result;
        release(front);
    }
    split(result, size);
    return result;
}

/**
 * @funcname __malloc_init
 *
 * @description
 * Sets up the allocator at the start and at each restart of the partition
 * (pok_partition_start(), once the heap starts): no free block and no arena
 * yet, so that smalloc() can use the whole heap; the first allocation makes the
 * arena (open_arena()).
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @row{heap_limit, char *, The lowest address of the arena, the limit of
 *   smalloc()}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (the bounds of the heap)}
 * @endtable
 *
 * @locals
 * @table
 * @row{fl, uint32_t, A first-level class}
 * @row{sl, uint32_t, A second-level class}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC___MALLOC_INIT_01}: @p{__malloc_init()} shall
 *   initialize the lock of the allocator and leave no free block in its
 *   classes.
 *   @traced_from{SRQ_LIBC_STDLIB_024, SRQ_LIBC_STDLIB_025}
 *   @traces_to{LLRQ_LIBC_MALLOC___MALLOC_INIT_01,
 *     LLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 * - @hlrid{HLRQ_LIBC_MALLOC___MALLOC_INIT_02}: @p{__malloc_init()} shall leave
 *   no arena, so that @p smalloc() can use the whole heap, and set
 *   @p{heap_limit} to the end of the heap.
 *   @traced_from{SRQ_LIBC_STDLIB_024}
 *   @traces_to{LLRQ_LIBC_MALLOC___MALLOC_INIT_02,
 *     LLRQ_LIBC_MALLOC___MALLOC_INIT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC___MALLOC_INIT_01}: @p{__malloc_init()} shall call
 *   @p msection_init() once with the address of @p{state.lock}.
 *   @traced_from{HLRQ_LIBC_MALLOC___MALLOC_INIT_01}
 * - @llrid{LLRQ_LIBC_MALLOC___MALLOC_INIT_02}: @p{__malloc_init()} shall set
 *   @p{state.first} and @p{state.sentinel} to @p NULL, and @p{state.fl_bitmap},
 *   each element of @p{state.sl_bitmap} and each element of
 *   @p{state.free_lists} to 0 or @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC___MALLOC_INIT_01,
 *     HLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 * - @llrid{LLRQ_LIBC_MALLOC___MALLOC_INIT_03}: @p{__malloc_init()} shall set
 *   @p{heap_limit} to @p{kshd.heap_end}.
 *   @traced_from{HLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 *
 * @design
 * 1. Call @p msection_init() with the argument @p{&state.lock}.
 *    @llrref{LLRQ_LIBC_MALLOC___MALLOC_INIT_01}
 * 2. Set @p{state.first} to @p NULL. @llrref{LLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 * 3. Set @p{state.sentinel} to @p NULL.
 *    @llrref{LLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 * 4. Set @p{state.fl_bitmap} to @p{0U}.
 *    @llrref{LLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 * 5. Set @p fl to @p{0U}; then while @p fl is less than @p{MALLOC_FL_COUNT},
 *    repeat (after each pass: increment @p fl):
 *    @llrref{LLRQ_LIBC_MALLOC___MALLOC_INIT_02}
 *    1. Set @p{state.sl_bitmap[fl]} to @p{0U}.
 *    2. Set @p sl to @p{0U}; then while @p sl is less than @p{MALLOC_SL_COUNT},
 *       repeat (after each pass: increment @p sl):
 *       1. Set @p{state.free_lists[fl][sl]} to @p NULL.
 * 6. Set @p{heap_limit} to @p{kshd.heap_end}.
 *    @llrref{LLRQ_LIBC_MALLOC___MALLOC_INIT_03}
 *
 * @calls
 * - msection_init()
 */
void __malloc_init(void)
{
    uint32_t fl;
    uint32_t sl;

    msection_init(&state.lock);
    state.first = NULL;
    state.sentinel = NULL;
    state.fl_bitmap = 0U;
    for (fl = 0U; fl < MALLOC_FL_COUNT; fl++) {
        state.sl_bitmap[fl] = 0U;
        for (sl = 0U; sl < MALLOC_SL_COUNT; sl++) {
            state.free_lists[fl][sl] = NULL;
        }
    }
    heap_limit = kshd.heap_end;
}

/**
 * @funcname malloc
 *
 * @description
 * Allocates memory for an object of a size, aligned to MALLOC_ALIGN (C
 * standard), from the heap of the partition, in any mode of the partition; a
 * size of 0 gives the smallest block, which must not be used to access an
 * object. The time of a call doesn't depend on the earlier allocations (TLSF).
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size in bytes.}
 * @endtable
 *
 * @return A pointer to the memory, or NULL with errno set to ENOMEM.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{block, malloc_block_t *, The block allocated}
 * @row{result, void *, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_MALLOC_01}: If @p size is from 1 to @p{MALLOC_MAX}
 *   and the heap of the partition has room for it, @p malloc() shall return a
 *   pointer to memory of @p size bytes or more, aligned to @p{MALLOC_ALIGN} and
 *   apart from any other memory allocated, in any mode of the partition,
 *   without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_STDLIB_024, SRQ_LIBC_STDLIB_025}
 *   @traces_to{LLRQ_LIBC_MALLOC_MALLOC_01, LLRQ_LIBC_MALLOC_MALLOC_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_MALLOC_02}: If @p size is 0 and the heap of the
 *   partition has room for @p{MALLOC_MIN} bytes, @p malloc() shall return a
 *   pointer to memory of @p{MALLOC_MIN} bytes, apart from any other memory
 *   allocated.
 *   @traced_from{SRQ_LIBC_STDLIB_018}
 *   @traces_to{LLRQ_LIBC_MALLOC_MALLOC_01, LLRQ_LIBC_MALLOC_MALLOC_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_MALLOC_03}: If @p size is greater than
 *   @p{MALLOC_MAX} or the heap of the partition has no room for it, @p malloc()
 *   shall return @p NULL and set @p errno to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STDLIB_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_MALLOC_01, LLRQ_LIBC_MALLOC_MALLOC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_MALLOC_01}: If and only if @p size is less than or
 *   equal to @p{MALLOC_MAX}, @p malloc() shall call @p msection_enter() once
 *   with the lock of the allocator, then @p allocate() once with the result of
 *   @p adjust() for @p size, then @p msection_leave() once with the lock.
 *   @traced_from{HLRQ_LIBC_MALLOC_MALLOC_01, HLRQ_LIBC_MALLOC_MALLOC_02,
 *     HLRQ_LIBC_MALLOC_MALLOC_03}
 * - @llrid{LLRQ_LIBC_MALLOC_MALLOC_02}: If @p allocate() returns a block,
 *   @p malloc() shall return the address of its memory, the address of its
 *   member @p next_free.
 *   @traced_from{HLRQ_LIBC_MALLOC_MALLOC_01, HLRQ_LIBC_MALLOC_MALLOC_02}
 * - @llrid{LLRQ_LIBC_MALLOC_MALLOC_03}: If @p size is greater than
 *   @p{MALLOC_MAX} or @p allocate() returns @p NULL, @p malloc() shall set
 *   @p errno to @p{ENOMEM} and return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_MALLOC_03}
 *
 * @design
 * 1. Set @p block to @p NULL. @llrref{LLRQ_LIBC_MALLOC_MALLOC_03}
 * 2. Set @p result to @p NULL. @llrref{LLRQ_LIBC_MALLOC_MALLOC_03}
 * 3. If @p size is less than or equal to @p{MALLOC_MAX}:
 *    @llrref{LLRQ_LIBC_MALLOC_MALLOC_01}
 *    1. Call @p msection_enter() with the argument @p{&state.lock}.
 *    2. Call @p allocate() with the result of @p adjust() for @p size, and
 *       store the result in @p block.
 *    3. Call @p msection_leave() with the argument @p{&state.lock}.
 * 4. If @p block is not @p NULL: @llrref{LLRQ_LIBC_MALLOC_MALLOC_02}
 *    1. Set @p result to @p{&block->next_free}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_MALLOC_MALLOC_03}
 *    1. Set @p errno to @p{ENOMEM}.
 * 6. Return @p result. @llrref{LLRQ_LIBC_MALLOC_MALLOC_02},
 *    @llrref{LLRQ_LIBC_MALLOC_MALLOC_03}
 *
 * @calls
 * - msection_enter()
 * - adjust()
 * - allocate()
 * - msection_leave()
 * - `__errno_location()`
 */
void *malloc(size_t size)
{
    malloc_block_t *block = NULL;
    void *result = NULL;

    if (size <= MALLOC_MAX) {
        msection_enter(&state.lock);
        block = allocate(adjust(size));
        msection_leave(&state.lock);
    }
    if (block != NULL) {
        result = &block->next_free;
    } else {
        errno = ENOMEM;
    }
    return result;
}

/**
 * @funcname free
 *
 * @description
 * Releases memory that malloc(), calloc(), realloc(), reallocarray() or
 * aligned_alloc() gave, for later allocations, merged with the free memory
 * around it (C standard). Memory that they didn't give, or memory already
 * released, is reported to the health monitor as an application error and left
 * as it is.
 *
 * @params
 * @table
 * @row{ptr, void *, [in] The memory, or NULL.}
 * @endtable
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{block, malloc_block_t *, The block of the memory}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_FREE_01}: If @p ptr is memory that the allocation
 *   functions gave and that is not released, @p free() shall release it for
 *   later allocations, merged with the free memory before and after it, in any
 *   mode of the partition, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_022, SRQ_LIBC_STDLIB_025}
 *   @traces_to{LLRQ_LIBC_MALLOC_FREE_01, LLRQ_LIBC_MALLOC_FREE_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_FREE_02}: If @p ptr is @p NULL, @p free() shall do
 *   nothing.
 *   @traced_from{SRQ_LIBC_STDLIB_022}
 *   @traces_to{LLRQ_LIBC_MALLOC_FREE_04}
 * - @hlrid{HLRQ_LIBC_MALLOC_FREE_03}: If @p ptr is not @p NULL and is not
 *   memory that the allocation functions gave and that is not released,
 *   @p free() shall leave the memory of the arena as it is and raise the
 *   application error
 *   @p{\"free() or realloc() of memory that malloc() didn't give\"} to the
 *   health monitor of the partition.
 *   @traced_from{SRQ_LIBC_STDLIB_022}
 *   @traces_to{LLRQ_LIBC_MALLOC_FREE_01, LLRQ_LIBC_MALLOC_FREE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_FREE_01}: If @p ptr is not @p NULL, @p free() shall
 *   call @p msection_enter() once with the lock of the allocator, then
 *   @p valid_block() once with @p ptr, then @p msection_leave() once with the
 *   lock.
 *   @traced_from{HLRQ_LIBC_MALLOC_FREE_01, HLRQ_LIBC_MALLOC_FREE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_FREE_02}: If @p valid_block() returns a block,
 *   @p free() shall call @p release() once with it before leaving the lock.
 *   @traced_from{HLRQ_LIBC_MALLOC_FREE_01}
 * - @llrid{LLRQ_LIBC_MALLOC_FREE_03}: If @p valid_block() returns @p NULL,
 *   @p free() shall call @p bad_pointer() once after leaving the lock.
 *   @traced_from{HLRQ_LIBC_MALLOC_FREE_03}
 * - @llrid{LLRQ_LIBC_MALLOC_FREE_04}: If @p ptr is @p NULL, @p free() shall
 *   call no function.
 *   @traced_from{HLRQ_LIBC_MALLOC_FREE_02}
 *
 * @design
 * 1. If @p ptr is not @p NULL: @llrref{LLRQ_LIBC_MALLOC_FREE_01},
 *    @llrref{LLRQ_LIBC_MALLOC_FREE_04}
 *    1. Call @p msection_enter() with the argument @p{&state.lock}.
 *    2. Call @p valid_block() with the argument @p ptr, and store the result in
 *       @p block.
 *    3. If @p block is not @p NULL: @llrref{LLRQ_LIBC_MALLOC_FREE_02}
 *       1. Call @p release() with the argument @p block.
 *    4. Call @p msection_leave() with the argument @p{&state.lock}.
 *    5. If @p block is @p NULL: @llrref{LLRQ_LIBC_MALLOC_FREE_03}
 *       1. Call @p bad_pointer().
 *
 * @calls
 * - msection_enter()
 * - valid_block()
 * - release()
 * - msection_leave()
 * - bad_pointer()
 */
void free(void *ptr)
{
    malloc_block_t *block;

    if (ptr != NULL) {
        msection_enter(&state.lock);
        block = valid_block(ptr);
        if (block != NULL) {
            release(block);
        }
        msection_leave(&state.lock);
        if (block == NULL) {
            bad_pointer();
        }
    }
}

/**
 * @funcname calloc
 *
 * @description
 * Allocates memory for an array of objects, with all its bytes 0 (C standard),
 * as malloc() does for their total size.
 *
 * @params
 * @table
 * @row{nelem, size_t, [in] The number of objects.}
 * @row{elsize, size_t, [in] The size of an object in bytes.}
 * @endtable
 *
 * @return A pointer to the memory, or NULL with errno set to ENOMEM.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, void *, The value to return}
 * @row{total, size_t, The size of the array}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_CALLOC_01}: If @p nelem times @p elsize doesn't
 *   overflow a @p{size_t} and @p malloc() allocates that size, @p calloc()
 *   shall return a pointer to that memory with all its bytes 0, without
 *   changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_019, SRQ_LIBC_STDLIB_024, SRQ_LIBC_STDLIB_025}
 *   @traces_to{LLRQ_LIBC_MALLOC_CALLOC_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_CALLOC_02}: If @p nelem times @p elsize overflows a
 *   @p{size_t}, @p calloc() shall return @p NULL and set @p errno to
 *   @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STDLIB_019, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_CALLOC_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_CALLOC_03}: If @p malloc() can't allocate @p nelem
 *   times @p elsize bytes, @p calloc() shall return @p NULL with @p errno set
 *   to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STDLIB_019, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_CALLOC_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_CALLOC_01}: If @p elsize is not 0 and @p nelem is
 *   greater than @p{SIZE_MAX / elsize}, @p calloc() shall set @p errno to
 *   @p{ENOMEM} and return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_CALLOC_02}
 * - @llrid{LLRQ_LIBC_MALLOC_CALLOC_02}: If @p elsize is 0, or @p nelem is less
 *   than or equal to @p{SIZE_MAX / elsize}, @p calloc() shall call @p malloc()
 *   once with @p{nelem * elsize}, call @p memset() once with its result, 0 and
 *   that size if its result is not @p NULL, and return its result.
 *   @traced_from{HLRQ_LIBC_MALLOC_CALLOC_01, HLRQ_LIBC_MALLOC_CALLOC_03}
 *
 * @design
 * 1. Set @p result to @p NULL. @llrref{LLRQ_LIBC_MALLOC_CALLOC_01}
 * 2. If @p elsize is not equal to @p{0U} and @p nelem is greater than
 *    @p{SIZE_MAX / elsize}: @llrref{LLRQ_LIBC_MALLOC_CALLOC_01}
 *    1. Set @p errno to @p{ENOMEM}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_MALLOC_CALLOC_02}
 *    1. Set @p total to @p{nelem * elsize}.
 *    2. Call @p malloc() with the argument @p total, and store the result in
 *       @p result.
 *    3. If @p result is not @p NULL:
 *       1. Call @p memset() with the arguments @p result, @p 0 and @p total.
 * 4. Return @p result. @llrref{LLRQ_LIBC_MALLOC_CALLOC_01},
 *    @llrref{LLRQ_LIBC_MALLOC_CALLOC_02}
 *
 * @calls
 * - `__errno_location()`
 * - malloc()
 * - memset()
 */
void *calloc(size_t nelem, size_t elsize)
{
    void *result = NULL;
    size_t total;

    if ((elsize != 0U) && (nelem > (SIZE_MAX / elsize))) {
        errno = ENOMEM;
    } else {
        total = nelem * elsize;
        result = malloc(total);
        if (result != NULL) {
            (void) memset(result, 0, total);
        }
    }
    return result;
}

/**
 * @funcname realloc
 *
 * @description
 * Changes the size of memory that the allocation functions gave, keeping its
 * content up to the smaller of the two sizes, in place if it can or by moving
 * it (C standard). With NULL it is malloc(); a size of 0 gives the smallest
 * block. Memory that the allocation functions didn't give is reported to the
 * health monitor.
 *
 * @params
 * @table
 * @row{ptr, void *, [in] The memory, or NULL.}
 * @row{size, size_t, [in] The new size in bytes.}
 * @endtable
 *
 * @return A pointer to the memory of the new size, or NULL (with errno set to
 * ENOMEM if the memory can't be allocated).
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, void *, The value to return}
 * @row{block, malloc_block_t *, The block of ptr}
 * @row{old_size, size_t, The size of the memory of ptr}
 * @row{resized, bool, Whether the block changed size in place}
 * @row{length, size_t, The number of bytes to copy to the new block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOC_01}: If @p ptr is @p NULL, @p realloc()
 *   shall return the result of @p malloc() for @p size.
 *   @traced_from{SRQ_LIBC_STDLIB_020}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOC_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOC_02}: If @p ptr is memory that the
 *   allocation functions gave and that is not released, @p size is from 1 to
 *   @p{MALLOC_MAX} and the memory can be allocated, @p realloc() shall return a
 *   pointer to memory of @p size bytes or more whose content is that of @p ptr
 *   up to the smaller of the two sizes, in place or moved, the old memory
 *   released if it moved, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_020, SRQ_LIBC_STDLIB_024, SRQ_LIBC_STDLIB_025}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOC_02, LLRQ_LIBC_MALLOC_REALLOC_03,
 *     LLRQ_LIBC_MALLOC_REALLOC_04, LLRQ_LIBC_MALLOC_REALLOC_06}
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOC_03}: If @p ptr is memory that the
 *   allocation functions gave and that is not released and @p size is 0,
 *   @p realloc() shall return a pointer to the memory of @p ptr cut to
 *   @p{MALLOC_MIN} bytes.
 *   @traced_from{SRQ_LIBC_STDLIB_020}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOC_02, LLRQ_LIBC_MALLOC_REALLOC_03,
 *     LLRQ_LIBC_MALLOC_REALLOC_04}
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOC_04}: If @p ptr is memory that the
 *   allocation functions gave and that is not released, and @p size is greater
 *   than @p{MALLOC_MAX} or the memory can't be allocated, @p realloc() shall
 *   return @p NULL and set @p errno to @p{ENOMEM}, leaving @p ptr as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_020, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOC_02, LLRQ_LIBC_MALLOC_REALLOC_03,
 *     LLRQ_LIBC_MALLOC_REALLOC_05, LLRQ_LIBC_MALLOC_REALLOC_06}
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOC_05}: If @p ptr is not @p NULL and is not
 *   memory that the allocation functions gave and that is not released,
 *   @p realloc() shall raise the application error of @p free() for it to the
 *   health monitor and return @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_020}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOC_02, LLRQ_LIBC_MALLOC_REALLOC_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_01}: If @p ptr is @p NULL, @p realloc()
 *   shall call @p malloc() once with @p size and return its result.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_01}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_02}: If @p ptr is not @p NULL, @p realloc()
 *   shall call @p msection_enter() once with the lock of the allocator, then
 *   @p valid_block() once with @p ptr, then @p msection_leave() once with the
 *   lock.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_02, HLRQ_LIBC_MALLOC_REALLOC_03,
 *     HLRQ_LIBC_MALLOC_REALLOC_04, HLRQ_LIBC_MALLOC_REALLOC_05}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_03}: If @p valid_block() returns a block
 *   and @p size is less than or equal to @p{MALLOC_MAX}, @p realloc() shall
 *   call @p resize() once with the block and the result of @p adjust() for
 *   @p size, before leaving the lock.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_02, HLRQ_LIBC_MALLOC_REALLOC_03,
 *     HLRQ_LIBC_MALLOC_REALLOC_04}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_04}: If @p resize() returns @p true,
 *   @p realloc() shall return @p ptr.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_02, HLRQ_LIBC_MALLOC_REALLOC_03}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_05}: If @p valid_block() returns a block
 *   and @p size is greater than @p{MALLOC_MAX}, @p realloc() shall set @p errno
 *   to @p{ENOMEM} and return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_04}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_06}: If @p resize() returns @p false,
 *   @p realloc() shall call @p malloc() once with @p size and, if its result is
 *   not @p NULL, call @p memcpy() once with its result, @p ptr and the smaller
 *   of the size of the block and @p size, then @p free() once with @p ptr, and
 *   return the result of @p malloc().
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_02, HLRQ_LIBC_MALLOC_REALLOC_04}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOC_07}: If @p valid_block() returns @p NULL,
 *   @p realloc() shall call @p bad_pointer() once and return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOC_05}
 *
 * @design
 * 1. Set @p result to @p NULL. @llrref{LLRQ_LIBC_MALLOC_REALLOC_05},
 *    @llrref{LLRQ_LIBC_MALLOC_REALLOC_07}
 * 2. Set @p old_size to @p{0U}. @llrref{LLRQ_LIBC_MALLOC_REALLOC_06}
 * 3. Set @p resized to @p false. @llrref{LLRQ_LIBC_MALLOC_REALLOC_06}
 * 4. If @p ptr is @p NULL: @llrref{LLRQ_LIBC_MALLOC_REALLOC_01}
 *    1. Call @p malloc() with the argument @p size, and store the result in
 *       @p result.
 * 5. Otherwise: @llrref{LLRQ_LIBC_MALLOC_REALLOC_02}
 *    1. Call @p msection_enter() with the argument @p{&state.lock}.
 *    2. Call @p valid_block() with the argument @p ptr, and store the result in
 *       @p block.
 *    3. If @p block is not @p NULL and @p size is less than or equal to
 *       @p{MALLOC_MAX}: @llrref{LLRQ_LIBC_MALLOC_REALLOC_03}
 *       1. Call @p size_of() with the argument @p block, and store the result
 *          in @p old_size.
 *       2. Call @p resize() with the arguments @p block and the result of
 *          @p adjust() for @p size, and store the result in @p resized.
 *    4. Call @p msection_leave() with the argument @p{&state.lock}.
 *    5. If @p block is @p NULL: @llrref{LLRQ_LIBC_MALLOC_REALLOC_07}
 *       1. Call @p bad_pointer().
 *    6. Otherwise, if @p resized is true: @llrref{LLRQ_LIBC_MALLOC_REALLOC_04}
 *       1. Set @p result to @p ptr.
 *    7. Otherwise, if @p size is greater than @p{MALLOC_MAX}:
 *       @llrref{LLRQ_LIBC_MALLOC_REALLOC_05}
 *       1. Set @p errno to @p{ENOMEM}.
 *    8. Otherwise: @llrref{LLRQ_LIBC_MALLOC_REALLOC_06}
 *       1. Call @p malloc() with the argument @p size, and store the result in
 *          @p result.
 *       2. If @p result is not @p NULL:
 *          1. If @p old_size is less than @p size:
 *             1. Set @p length to @p old_size.
 *          2. Otherwise:
 *             1. Set @p length to @p size.
 *          3. Call @p memcpy() with the arguments @p result, @p ptr and
 *             @p length.
 *          4. Call @p free() with the argument @p ptr.
 * 6. Return @p result. @llrref{LLRQ_LIBC_MALLOC_REALLOC_01},
 *    @llrref{LLRQ_LIBC_MALLOC_REALLOC_04},
 *    @llrref{LLRQ_LIBC_MALLOC_REALLOC_05},
 *    @llrref{LLRQ_LIBC_MALLOC_REALLOC_06}, @llrref{LLRQ_LIBC_MALLOC_REALLOC_07}
 *
 * @calls
 * - malloc()
 * - msection_enter()
 * - valid_block()
 * - size_of()
 * - adjust()
 * - resize()
 * - msection_leave()
 * - bad_pointer()
 * - `__errno_location()`
 * - memcpy()
 * - free()
 */
void *realloc(void *ptr, size_t size)
{
    void *result = NULL;
    malloc_block_t *block;
    size_t old_size = 0U;
    bool resized = false;

    if (ptr == NULL) {
        result = malloc(size);
    } else {
        msection_enter(&state.lock);
        block = valid_block(ptr);
        if ((block != NULL) && (size <= MALLOC_MAX)) {
            old_size = size_of(block);
            resized = resize(block, adjust(size));
        }
        msection_leave(&state.lock);
        if (block == NULL) {
            bad_pointer();
        } else if (resized) {
            result = ptr;
        } else if (size > MALLOC_MAX) {
            errno = ENOMEM;
        } else {
            result = malloc(size);
            if (result != NULL) {
                size_t length;

                if (old_size < size) {
                    length = old_size;
                } else {
                    length = size;
                }
                (void) memcpy(result, ptr, length);
                free(ptr);
            }
        }
    }
    return result;
}

/**
 * @funcname reallocarray
 *
 * @description
 * Changes the size of memory that the allocation functions gave to that of an
 * array, as realloc() does, unless the size of the array overflows
 * (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{ptr, void *, [in] The memory, or NULL.}
 * @row{nelem, size_t, [in] The number of objects.}
 * @row{elsize, size_t, [in] The size of an object in bytes.}
 * @endtable
 *
 * @return The result of realloc(), or NULL with errno set to ENOMEM if the size
 * overflows.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, void *, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOCARRAY_01}: If @p nelem times @p elsize
 *   doesn't overflow a @p{size_t}, @p reallocarray() shall return the result of
 *   @p realloc() for @p ptr and that size.
 *   @traced_from{SRQ_LIBC_STDLIB_021}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOCARRAY_02}
 * - @hlrid{HLRQ_LIBC_MALLOC_REALLOCARRAY_02}: If @p nelem times @p elsize
 *   overflows a @p{size_t}, @p reallocarray() shall return @p NULL and set
 *   @p errno to @p{ENOMEM}, leaving @p ptr as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_021, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_REALLOCARRAY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOCARRAY_01}: If @p elsize is not 0 and
 *   @p nelem is greater than @p{SIZE_MAX / elsize}, @p reallocarray() shall set
 *   @p errno to @p{ENOMEM} and return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOCARRAY_02}
 * - @llrid{LLRQ_LIBC_MALLOC_REALLOCARRAY_02}: If @p elsize is 0, or @p nelem is
 *   less than or equal to @p{SIZE_MAX / elsize}, @p reallocarray() shall call
 *   @p realloc() once with @p ptr and @p{nelem * elsize}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_MALLOC_REALLOCARRAY_01}
 *
 * @design
 * 1. Set @p result to @p NULL. @llrref{LLRQ_LIBC_MALLOC_REALLOCARRAY_01}
 * 2. If @p elsize is not equal to @p{0U} and @p nelem is greater than
 *    @p{SIZE_MAX / elsize}: @llrref{LLRQ_LIBC_MALLOC_REALLOCARRAY_01}
 *    1. Set @p errno to @p{ENOMEM}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_MALLOC_REALLOCARRAY_02}
 *    1. Call @p realloc() with the arguments @p ptr and @p{nelem * elsize}, and
 *       store the result in @p result.
 * 4. Return @p result. @llrref{LLRQ_LIBC_MALLOC_REALLOCARRAY_01},
 *    @llrref{LLRQ_LIBC_MALLOC_REALLOCARRAY_02}
 *
 * @calls
 * - `__errno_location()`
 * - realloc()
 */
void *reallocarray(void *ptr, size_t nelem, size_t elsize)
{
    void *result = NULL;

    if ((elsize != 0U) && (nelem > (SIZE_MAX / elsize))) {
        errno = ENOMEM;
    } else {
        result = realloc(ptr, nelem * elsize);
    }
    return result;
}

/**
 * @funcname aligned_alloc
 *
 * @description
 * Allocates memory for an object of a size whose address is a multiple of an
 * alignment, a power of 2 (C standard); an alignment of MALLOC_ALIGN or less is
 * that of malloc().
 *
 * @params
 * @table
 * @row{alignment, size_t, [in] The alignment, a power of 2.}
 * @row{size, size_t, [in] The size in bytes.}
 * @endtable
 *
 * @return A pointer to the memory, or NULL with errno set to EINVAL or ENOMEM.
 *
 * @globals
 * @table
 * @row{state, malloc_state_t, The state of the allocator: the arena, the free
 *   lists and their bitmaps}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, void *, The value to return}
 * @row{block, malloc_block_t *, The block allocated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01}: If @p alignment is a power of 2
 *   and the memory can be allocated, @p aligned_alloc() shall return a pointer
 *   to memory of @p size bytes or more (@p{MALLOC_MIN} for 0) whose address is
 *   a multiple of @p alignment and of @p{MALLOC_ALIGN}, without changing
 *   @p errno.
 *   @traced_from{SRQ_LIBC_STDLIB_023, SRQ_LIBC_STDLIB_024, SRQ_LIBC_STDLIB_025}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02,
 *     LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_04, LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}
 * - @hlrid{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02}: If @p alignment is 0 or is not a
 *   power of 2, @p aligned_alloc() shall return @p NULL and set @p errno to
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_STDLIB_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01}
 * - @hlrid{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03}: If @p alignment is a power of 2,
 *   and @p size or @p alignment is greater than @p{MALLOC_MAX} or the memory
 *   can't be allocated, @p aligned_alloc() shall return @p NULL and set
 *   @p errno to @p{ENOMEM}.
 *   @traced_from{SRQ_LIBC_STDLIB_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02,
 *     LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03, LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01}: If @p alignment is 0, or
 *   @p alignment and @p{alignment - 1} have a bit set in common,
 *   @p aligned_alloc() shall set @p errno to @p{EINVAL} and return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02}: If @p alignment is a power of 2
 *   less than or equal to @p{MALLOC_ALIGN}, @p aligned_alloc() shall call
 *   @p malloc() once with @p size and return its result.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01,
 *     HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03}: If @p alignment is a power of 2
 *   greater than @p{MALLOC_ALIGN}, and @p size or @p alignment is greater than
 *   @p{MALLOC_MAX}, @p aligned_alloc() shall set @p errno to @p{ENOMEM} and
 *   return @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_04}: If @p alignment is a power of 2
 *   greater than @p{MALLOC_ALIGN}, and @p size and @p alignment are less than
 *   or equal to @p{MALLOC_MAX}, @p aligned_alloc() shall call
 *   @p msection_enter() once with the lock of the allocator, @p allocate() once
 *   with the result of @p adjust() for @p size plus @p alignment plus
 *   @p{MALLOC_HEADER} plus @p{MALLOC_MIN}, @p align_block() once with its
 *   result, @p alignment and the result of @p adjust() for @p size if that
 *   result is not @p NULL, and @p msection_leave() once with the lock, and
 *   return the address of the memory of the block that @p align_block()
 *   returns.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01}
 * - @llrid{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}: If @p allocate() returns
 *   @p NULL, @p aligned_alloc() shall set @p errno to @p{ENOMEM} and return
 *   @p NULL.
 *   @traced_from{HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01,
 *     HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03}
 *
 * @design
 * 1. Set @p result to @p NULL. @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01}
 * 2. Set @p block to @p NULL. @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}
 * 3. If @p alignment is equal to @p{0U} or @p{alignment & (alignment - 1U)} is
 *    not equal to @p{0U}: @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01}
 *    1. Set @p errno to @p{EINVAL}.
 * 4. Otherwise, if @p alignment is less than or equal to @p{MALLOC_ALIGN}:
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02}
 *    1. Call @p malloc() with the argument @p size, and store the result in
 *       @p result.
 * 5. Otherwise, if @p size is greater than @p{MALLOC_MAX} or @p alignment is
 *    greater than @p{MALLOC_MAX}: @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03}
 *    1. Set @p errno to @p{ENOMEM}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_04},
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}
 *    1. Call @p msection_enter() with the argument @p{&state.lock}.
 *    2. Call @p allocate() with the result of @p adjust() for @p size plus
 *       @p{alignment + MALLOC_HEADER + MALLOC_MIN}, and store the result in
 *       @p block.
 *    3. If @p block is not @p NULL:
 *       1. Call @p align_block() with the arguments @p block, @p alignment and
 *          the result of @p adjust() for @p size, and store the result in
 *          @p block.
 *    4. Call @p msection_leave() with the argument @p{&state.lock}.
 *    5. If @p block is not @p NULL: @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_04}
 *       1. Set @p result to @p{&block->next_free}.
 *    6. Otherwise: @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}
 *       1. Set @p errno to @p{ENOMEM}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01},
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02},
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_03},
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_04},
 *    @llrref{LLRQ_LIBC_MALLOC_ALIGNED_ALLOC_05}
 *
 * @calls
 * - `__errno_location()`
 * - malloc()
 * - msection_enter()
 * - adjust()
 * - allocate()
 * - align_block()
 * - msection_leave()
 */
void *aligned_alloc(size_t alignment, size_t size)
{
    void *result = NULL;
    malloc_block_t *block = NULL;

    if ((alignment == 0U) || ((alignment & (alignment - 1U)) != 0U)) {
        errno = EINVAL;
    } else if (alignment <= MALLOC_ALIGN) {
        result = malloc(size);
    } else if ((size > MALLOC_MAX) || (alignment > MALLOC_MAX)) {
        errno = ENOMEM;
    } else {
        msection_enter(&state.lock);
        block = allocate(adjust(size) + alignment + MALLOC_HEADER +
                         MALLOC_MIN);
        if (block != NULL) {
            block = align_block(block, alignment, adjust(size));
        }
        msection_leave(&state.lock);
        if (block != NULL) {
            result = &block->next_free;
        } else {
            errno = ENOMEM;
        }
    }
    return result;
}
