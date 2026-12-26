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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; the unused macro libjet_mem_get_alignment is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: <asp/alloc.h> is no longer
 * included: libja_mem_get_alignment(), which it declared, is a static
 * function of libpok/libcore/smalloc.c, and that header is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: the heap is shared with the
 * malloc() of the C library, whose arena grows down from the end of the heap
 * to heap_limit; the types and the constants of that allocator (TLSF) are
 * defined here.
 */

#ifndef LIBJET_ALLOC_H
#define LIBJET_ALLOC_H

#include <types.h>
#include <msection.h>

/* 
 * Allocate memory region of given size and alignment.
 * 
 * May be used only in init mode.
 */
/** @prototypes */
void* smalloc_aligned(size_t size, size_t alignment);

/* 
 * Allocate memory region of given size and alignment, suitable for any
 * object of size less-or-equal than given one.
 * 
 * May be used only in init mode.
 */
void* smalloc(size_t size);

/* 
 * Allocate memory region for array with given number of elements,
 * which element has given size and alignment, suitable for any
 * object of size less-or-equal than given one.
 * 
 * May be used only in init mode.
 */
void* scalloc(size_t nmemb, size_t size);

/* Sets up the allocator of malloc(): its arena at the end of the heap. */
void __malloc_init(void);
/** @endprototypes */


/* smalloc() has no free(): the memory it gives is never released. */

/* Set by the init, used by the alloc implementation. */
extern char* heap_current;

/*
 * The lowest address of the arena of malloc(), which grows down from the end
 * of the heap: smalloc() allocates below it, malloc() above heap_current.
 */
extern char* heap_limit;

/**
 * @name Constants of malloc()
 * The sizes and the classes of the blocks of the allocator of the C library
 * (TLSF, two-level segregated fit).
 * @{
 */

/**
 * @macroname MALLOC_ALIGN
 *
 * @description
 * The alignment of the blocks and of the memory that malloc() gives, in
 * bytes: 16, the largest alignment of the fundamental types.
 */
#define MALLOC_ALIGN 16U

/**
 * @macroname MALLOC_HEADER
 *
 * @description
 * The size of the header of a block in bytes (its two first members): 16.
 */
#define MALLOC_HEADER 16U

/**
 * @macroname MALLOC_MIN
 *
 * @description
 * The smallest size of the memory of a block in bytes: 16, room for the two
 * links of a free block.
 */
#define MALLOC_MIN 16U

/**
 * @macroname MALLOC_MAX
 *
 * @description
 * The largest size that malloc() accepts, in bytes: 2 to the power 30; with
 * the room for an alignment, the classes of MALLOC_FL_COUNT hold it.
 */
#define MALLOC_MAX ((size_t) 1U << 30)

/**
 * @macroname MALLOC_FREE
 *
 * @description
 * The bit of the member size of a block that is set if the block is free.
 */
#define MALLOC_FREE 1U

/**
 * @macroname MALLOC_SL_LOG2
 *
 * @description
 * The logarithm in base 2 of the number of second-level classes of each
 * first-level class: 4.
 */
#define MALLOC_SL_LOG2 4U

/**
 * @macroname MALLOC_SL_COUNT
 *
 * @description
 * The number of second-level classes of each first-level class: 16.
 */
#define MALLOC_SL_COUNT 16U

/**
 * @macroname MALLOC_SMALL
 *
 * @description
 * The size below which the blocks are in the first-level class 0, which has
 * one second-level class for each multiple of MALLOC_ALIGN: 256.
 */
#define MALLOC_SMALL 256U

/**
 * @macroname MALLOC_FL_SHIFT
 *
 * @description
 * The logarithm in base 2 of MALLOC_SMALL: 8. A size of MALLOC_SMALL or more
 * whose highest bit is b is in the first-level class b - MALLOC_FL_SHIFT + 1.
 */
#define MALLOC_FL_SHIFT 8U

/**
 * @macroname MALLOC_FL_COUNT
 *
 * @description
 * The number of first-level classes: 25, for the sizes below 2 to the power
 * 32.
 */
#define MALLOC_FL_COUNT 25U

/** @} */

/* A block of the arena of malloc() (struct malloc_block, below). */
typedef struct malloc_block malloc_block_t;

/**
 * @typename malloc_block_t
 *
 * @description
 * A block of the arena of malloc(): a header of MALLOC_HEADER bytes, then the
 * memory of the block. The blocks lie one after the other from heap_limit to
 * the end of the arena, where a block of size 0, never free, ends them. A
 * free block keeps the links of its free list in the start of its memory.
 */
struct malloc_block {
    /** The block just before it in the arena, or NULL for the first */
    malloc_block_t* prev_phys;
    /** The size of its memory in bytes, with MALLOC_FREE set if it is free */
    size_t size;
    /** A free block: the next block of its free list, or NULL */
    malloc_block_t* next_free;
    /** A free block: the previous block of its free list, or NULL */
    malloc_block_t* prev_free;
};

/**
 * @typename malloc_state_t
 *
 * @description
 * The state of the allocator of malloc(): its lock, the first block of its
 * arena and the free lists of the classes, with the bitmaps of the classes
 * that have a free block.
 */
typedef struct {
    msection_t lock;            /**< The lock of the allocator */
    malloc_block_t* first;      /**< The lowest block, or NULL if no arena */
    malloc_block_t* sentinel;   /**< The block of size 0 at the end */
    uint32_t fl_bitmap;         /**< Bit fl set if a class fl has one */
    /** Bit sl of element fl set if the class (fl, sl) has a free block */
    uint32_t sl_bitmap[MALLOC_FL_COUNT];
    /** The first free block of each class (fl, sl), or NULL */
    malloc_block_t* free_lists[MALLOC_FL_COUNT][MALLOC_SL_COUNT];
} malloc_state_t;

#endif /* LIBJET_ALLOC_H */

