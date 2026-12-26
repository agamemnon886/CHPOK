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
 * kernel/arch/x86/uaccess.c to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: ja_addr_to_gdb() and
 * ja_addr_to_gdb_ro() for the GDB server (ported from
 * kernel/arch/x86/uaccess.c): a user space gives access only to its own
 * memory, the kernel to the memory below the partitions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: ja_x86_64_space_t is used by its
 * typedef name.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/uaccess.c (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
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
 * Modified by Kirill Brazhnikov, 2026-12-06: ja_check_access_exec(), which
 * had the same code in kernel/csps/x86_64/uaccess.c and
 * kernel/csps/arm64/uaccess.c, is moved to kernel/csps/common/uaccess.c,
 * built for both architectures; it uses ja_space_t, the type of both (it
 * was ja_x86_64_space_t and ja_arm64_space_t); the identifiers of its
 * requirements no longer name the architecture.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_space_t is in
 * <asp/deployment.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/common/uaccess.c; the comments name the files by their new
 * places.
 */

/**
 * @file
 * The check of a user address for execution, the same on x86_64 and arm64
 * (the other checks of user addresses are in jetos/csps/x86_64/src/uaccess.c
 * and jetos/csps/arm64/src/uaccess.c).
 */

#include <asp/uaccess.h>
#include <assert.h>
#include <asp/deployment.h>

/* The private header of the architecture (jetos/csps/<arch>). */
#include "space.h"

/*
 * MISRA C:2025 Rule 11.6 deviation (this file): user-space addresses are
 * checked against the partition's memory as integers.
 */

/**
 * @funcname ja_check_access_exec
 *
 * @description
 * Tells whether a user address is in a space's code and data (may be executed).
 *
 * @params
 * @table
 * @row{addr, void * JET_USER, [in] The user address.}
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @endtable
 *
 * @return TRUE if it may be executed.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_space_t *, The space}
 * @row{start, uintptr_t, The address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01}: If a user address lies
 *   in the code and data of a space, where code may be executed,
 *   @p ja_check_access_exec() shall return true.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01}
 * - @hlrid{HLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}: If a user address does
 *   not lie in the code and data of a space, @p ja_check_access_exec() shall
 *   return false.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01}: If @p addr is less than
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p size_normal of
 *   @p{ja_spaces[space_id - 1]} and is not less than
 *   @p{POK_PARTITION_MEMORY_BASE}, @p ja_check_access_exec() shall return true.
 *   @traced_from{HLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01}
 * - @llrid{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}: If @p addr is not less
 *   than @p{POK_PARTITION_MEMORY_BASE} plus @p size_normal of
 *   @p{ja_spaces[space_id - 1]}, or is less than @p{POK_PARTITION_MEMORY_BASE},
 *   @p ja_check_access_exec() shall return false.
 *   @traced_from{HLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}
 *
 * @design
 * 1. Set @p{start} to @p{(uintptr_t)addr}.
 *    @llrref{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01},
 *    @llrref{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}
 * 2. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01},
 *    @llrref{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}
 * 3. Return @p{(start < (POK_PARTITION_MEMORY_BASE + space->size_normal)) &&
 *    (start >=} @p{POK_PARTITION_MEMORY_BASE)}.
 *    @llrref{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_01},
 *    @llrref{LLRQ_UACCESS_JA_CHECK_ACCESS_EXEC_02}
 *
 * @calls
 * None.
 */
pok_bool_t ja_check_access_exec(void* JET_USER addr, jet_space_id space_id)
{
    assert(space_id != 0U);

    uintptr_t start = (uintptr_t)addr;

    ja_space_t* space = &ja_spaces[space_id - 1U];

    /*
     * Only code and data could be executed by user:
     *   [POK_PARTITION_MEMORY_BASE;
     *    POK_PARTITION_MEMORY_BASE + space->size_normal)
     */

    return (start < (POK_PARTITION_MEMORY_BASE + space->size_normal))
        && (start >= POK_PARTITION_MEMORY_BASE);
}
