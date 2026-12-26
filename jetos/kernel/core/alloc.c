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
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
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
 */

/**
 * @file
 * Kernel memory allocation with the alignment the architecture wants for
 * the size.
 */

#include <alloc.h>

/**
 * @funcname jet_mem_alloc
 *
 * @description
 * Allocates kernel memory (at initialization), aligned as the architecture
 * wants for an object of that size.
 *
 * @params
 * @table
 * @row{size, size_t, [in] The size in bytes.}
 * @endtable
 *
 * @return The allocated memory.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ALLOC_JET_MEM_ALLOC_01}: @p jet_mem_alloc() shall give the
 *   kernel memory of a requested size from the kernel heap, aligned as the
 *   architecture requires for an object of that size.
 *   @traced_from{SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_ALLOC_JET_MEM_ALLOC_01}
 *
 * @llr
 * - @llrid{LLRQ_ALLOC_JET_MEM_ALLOC_01}: @p jet_mem_alloc() shall return the
 *   result of @p ja_mem_alloc_aligned() called with @p size and the alignment
 *   that @p ja_mem_get_alignment() gives for @p size.
 *   @traced_from{HLRQ_ALLOC_JET_MEM_ALLOC_01}
 *
 * @design
 * 1. Call @p ja_mem_alloc_aligned() with the arguments @p size and
 *    @p{ja_mem_get_alignment(size)}, and return its result.
 *    @llrref{LLRQ_ALLOC_JET_MEM_ALLOC_01}
 *
 * @calls
 * - ja_mem_alloc_aligned()
 * - ja_mem_get_alignment()
 */
void* jet_mem_alloc (size_t size)
{
    return ja_mem_alloc_aligned(size, ja_mem_get_alignment(size));
}
