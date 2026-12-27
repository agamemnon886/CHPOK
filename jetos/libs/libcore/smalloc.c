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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; internal
 * linkage for file-local definitions; deviations are documented where a
 * guideline can't be followed; heap exhaustion raises an application
 * error instead of calling abort().
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: if the health monitor ignores
 * the heap exhaustion error, the partition goes IDLE instead of getting
 * NULL, which its callers don't check. Doxygen headers for the file and its
 * functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The file is moved from libpok/core/ to libpok/libcore/.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: libja_mem_get_alignment() is
 * moved here, as a static function, from libpok/arch/x86_64/arch.c and
 * libpok/arch/arm64/arch.c, which had the same code for both architectures.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: smalloc() and scalloc() allocate
 * below heap_limit, the start of the arena of malloc(), which grows down from
 * the end of the heap, instead of below the end of the heap.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: heap_exhausted() is defined
 * without _Noreturn, a promise that nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The partition's heap: allocation at initialization (not in NORMAL mode),
 * never freed.
 */

#include <smalloc.h>
#include <kernel_shared_data.h>
#include <core/assert_os.h>
/*
 * MISRA C:2025 Rule 21.6 deviation: printf() is JetOS's own console output
 * (a syscall to the JetOS console); no streams or files are used.
 */
#include <stdio.h>
#include <core/syscall.h>
#include <core/partition.h>
#include <utils.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): aligned addresses are
 * computed in the heap and returned as pointers to void.
 * MISRA C:2025 Rule 18.4 deviation (this file): objects are carved out of
 * the heap by adding sizes to addresses.
 */

/**
 * @funcname heap_exhausted
 *
 * @description
 * Reports that the partition heap is exhausted: as an application error, as if
 * the health monitor ignores the error, the heap is still exhausted and the
 * callers don't expect NULL, so the partition goes IDLE.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{msg, static const char[40], The message of the error}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p printf() with the argument
 *    @p{"ERROR: Failed to allocate memory from the heap.\n"}.
 * 2. Call @p printf() with the argument @p{"NOTE: Probably, you need to
 *    configure more heap for the partition.\n"}.
 * 3. Call @p pok_error_raise_application_error() with the arguments @p msg and
 *    @p{sizeof(msg) - 1U}.
 * 4. Repeat forever:
 *    1. Call @p pok_partition_set_mode_current() with the argument
 *       @p{POK_PARTITION_MODE_IDLE}.
 *
 * @calls
 * - printf()
 * - pok_error_raise_application_error()
 * - pok_partition_set_mode_current()
 */
/*
 * The partition heap is exhausted. Reported as an application error, as
 * abort() used to do (MISRA C:2025 Rule 21.8: no abort()). Doesn't return:
 * if the health monitor ignores the error, the heap is still exhausted and
 * the callers don't expect NULL, so the partition goes IDLE.
 */
static void heap_exhausted(void)
{
    static const char msg[] = "Failed to allocate memory from the heap";

    (void) printf("ERROR: Failed to allocate memory from the heap.\n");
    (void) printf(
        "NOTE: Probably, you need to configure more heap for the partition.\n");
    (void) pok_error_raise_application_error(msg, sizeof(msg) - 1U);
    for (;;) {
        // Setting the IDLE mode doesn't return.
        (void) pok_partition_set_mode(POK_PARTITION_MODE_IDLE);
    }
}

/**
 * @funcname libja_mem_get_alignment
 *
 * @description
 * Returns the alignment for an object of a size: 1, 2, 4, 8 or 16 bytes, the
 * same on x86_64 and arm64.
 *
 * @params
 * @table
 * @row{obj_size, size_t, [in] The size.}
 * @endtable
 *
 * @return The alignment.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p obj_size is less than or equal to @p{1U}:
 *    1. Return @p 1.
 * 2. Otherwise, if @p obj_size is less than @p{4U}:
 *    1. Return @p 2.
 * 3. Otherwise, if @p obj_size is less than @p{8U}:
 *    1. Return @p 4.
 * 4. Otherwise, if @p obj_size is less than @p{16U}:
 *    1. Return @p 8.
 * 5. Otherwise:
 *    1. Return @p 16.
 *
 * @calls
 * None.
 */
static size_t libja_mem_get_alignment(size_t obj_size)
{
    if(obj_size <= 1U) {
        return 1;
    }
    else if(obj_size < 4U) {
        return 2;
    }
    else if(obj_size < 8U) {
        return 4;
    }
    else if(obj_size < 16U) {
        return 8;
    }
    else {
        return 16;
    }
}

/**
 * @funcname smalloc_aligned
 *
 * @description
 * Allocates memory of a size and alignment from the partition heap (not in
 * NORMAL mode); an exhausted heap doesn't return.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size.}
 * @row{alignment, size_t, [in] The alignment.}
 * @endtable
 *
 * @return The memory, or NULL for size 0.
 *
 * @globals
 * @table
 * @row{heap_current, char *, The end of the partition's heap used so far}
 * @row{heap_limit, char *, The lowest address of the arena of malloc(), the
 *   limit of smalloc()}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{obj_end, char *, Its end}
 * @row{obj_start, char *, The start of the memory}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Check that @p{kshd.partition_mode != POK_PARTITION_MODE_NORMAL} holds
 *    (assert_os: stop otherwise).
 * 2. If @p size is equal to @p{0U}:
 *    1. Return @p NULL.
 * 3. Call @p ALIGN_PTR() with the arguments @p heap_current and @p alignment,
 *    and store the result in @p obj_start.
 * 4. Set @p obj_end to @p{obj_start + size}.
 * 5. If @p obj_end is greater than @p{heap_limit}:
 *    1. Call @p heap_exhausted().
 * 6. Set @p heap_current to @p obj_end.
 * 7. Return @p obj_start.
 *
 * @calls
 * - assertion_os_fail()
 * - ALIGN_PTR()
 * - heap_exhausted()
 */
void* smalloc_aligned(size_t size, size_t alignment)
{
    assert_os(kshd.partition_mode != POK_PARTITION_MODE_NORMAL);

    if(size == 0U) {
        return NULL;
    }

    char* obj_start = ALIGN_PTR(heap_current, alignment);
    char* obj_end = obj_start + size;

    if(obj_end > heap_limit)
    {
        heap_exhausted(); // Doesn't return.
    }

    heap_current = obj_end;

    return obj_start;
}

/**
 * @funcname smalloc
 *
 * @description
 * Allocates memory of a size from the partition heap, with the alignment for
 * its size.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size.}
 * @endtable
 *
 * @return The memory, or NULL for size 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p smalloc_aligned() with the arguments @p size and
 *    @p{libja_mem_get_alignment(size)}, and return its result.
 *
 * @calls
 * - smalloc_aligned()
 * - libja_mem_get_alignment()
 */
void* smalloc(size_t size)
{
    return smalloc_aligned(size, libja_mem_get_alignment(size));
}

/**
 * @funcname scalloc
 *
 * @description
 * Allocates an array from the partition heap, with the alignment of its
 * elements.
 *
 * @params
 * @table
 * @row{nmemb, size_t, [in] The number of elements.}
 * @row{size, size_t, [in] The size of an element.}
 * @endtable
 *
 * @return The memory, or NULL for 0 elements or size 0.
 *
 * @globals
 * @table
 * @row{heap_current, char *, The end of the partition's heap used so far}
 * @row{heap_limit, char *, The lowest address of the arena of malloc(), the
 *   limit of smalloc()}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{alignment, size_t, The alignment of an element}
 * @row{mem_end, char *, Its end}
 * @row{mem_start, char *, The start of the memory}
 * @row{stride, size_t, The distance between elements}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p size is equal to @p{0U} or @p nmemb is equal to @p{0U}:
 *    1. Return @p NULL.
 * 2. If @p nmemb is equal to @p{1U}:
 *    1. Call @p smalloc() with the argument @p size, and return its result.
 * 3. Call @p libja_mem_get_alignment() with the argument @p size, and store the
 *    result in @p alignment.
 * 4. Call @p ALIGN() with the arguments @p size and @p alignment, and store the
 *    result in @p stride.
 * 5. Call @p ALIGN_PTR() with the arguments @p heap_current and @p alignment,
 *    and store the result in @p mem_start.
 * 6. Set @p mem_end to @p{mem_start + (stride * (nmemb - 1U)) + size}.
 * 7. If @p mem_end is greater than @p{heap_limit}:
 *    1. Call @p heap_exhausted().
 * 8. Set @p heap_current to @p mem_end.
 * 9. Return @p mem_start.
 *
 * @calls
 * - smalloc()
 * - libja_mem_get_alignment()
 * - ALIGN()
 * - ALIGN_PTR()
 * - heap_exhausted()
 */
void* scalloc(size_t nmemb, size_t size)
{
    if((size == 0U) || (nmemb == 0U)) {
        return NULL;
    }

    if(nmemb == 1U) {
        return smalloc(size);
    }

    size_t alignment = libja_mem_get_alignment(size);
    size_t stride = ALIGN(size, alignment);

    char* mem_start = ALIGN_PTR(heap_current, alignment);
    char* mem_end = mem_start + (stride * (nmemb - 1U)) + size;

    if(mem_end > heap_limit)
    {
        heap_exhausted(); // Doesn't return.
    }

    heap_current = mem_end;

    return mem_start;
}
