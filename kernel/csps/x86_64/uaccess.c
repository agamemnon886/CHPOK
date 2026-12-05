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
 */

/**
 * @file
 * Access to user memory on x86_64: checks of user addresses and their
 * translation to kernel addresses, also for GDB.
 */

#include <asp/uaccess.h>
#include <assert.h>
#include "space.h"

// TODO: Revisit (see also pok_space_* code in arch.h)

/**
 * @funcname x86_64_check_access
 *
 * @description
 * Checks that a user area is inside a space's code, data and heap, or inside
 * its stacks.
 *
 * @params
 * @table
 * @row{addr, const void * JET_USER, [in] The user address.}
 * @row{size, size_t, [in] The size (not 0).}
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @endtable
 *
 * @return TRUE if the area is accessible.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_x86_64_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{end, uintptr_t, The end of the area}
 * @row{space, ja_x86_64_space_t *, The space}
 * @row{start, uintptr_t, The start of the area}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_CHECK_ACCESS_01}: If an area of a user space
 *   does not wrap around the address space and lies in the code, data and heap
 *   of the space or in the stacks of the space in use, @p x86_64_check_access()
 *   shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_X86_64_CHECK_ACCESS_02,
 *     LLRQ_UACCESS_X86_64_CHECK_ACCESS_04}
 * - @hlrid{HLRQ_UACCESS_X86_64_CHECK_ACCESS_02}: If an area of a user space
 *   wraps around the address space, or lies neither in the code, data and heap
 *   of the space nor in its stacks in use, @p x86_64_check_access() shall
 *   return @p{FALSE}.
 *   @traced_from{SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_X86_64_CHECK_ACCESS_01,
 *     LLRQ_UACCESS_X86_64_CHECK_ACCESS_03, LLRQ_UACCESS_X86_64_CHECK_ACCESS_05,
 *     LLRQ_UACCESS_X86_64_CHECK_ACCESS_06}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_CHECK_ACCESS_01}: If @p addr plus @p size is
 *   less than @p addr, @p x86_64_check_access() shall return @p{FALSE}.
 *   @traced_from{HLRQ_UACCESS_X86_64_CHECK_ACCESS_02}
 * - @llrid{LLRQ_UACCESS_X86_64_CHECK_ACCESS_02}: If @p addr plus @p size is not
 *   less than @p addr and is not greater than @p{POK_PARTITION_MEMORY_BASE}
 *   plus @p heap_end of @p{ja_spaces[space_id - 1]}, and @p addr is not less
 *   than @p{POK_PARTITION_MEMORY_BASE}, @p x86_64_check_access() shall return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_UACCESS_X86_64_CHECK_ACCESS_01}
 * - @llrid{LLRQ_UACCESS_X86_64_CHECK_ACCESS_03}: If @p addr plus @p size is not
 *   less than @p addr and is not greater than @p{POK_PARTITION_MEMORY_BASE}
 *   plus @p heap_end of the space, and @p addr is less than
 *   @p{POK_PARTITION_MEMORY_BASE}, @p x86_64_check_access() shall return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_UACCESS_X86_64_CHECK_ACCESS_02}
 * - @llrid{LLRQ_UACCESS_X86_64_CHECK_ACCESS_04}: If @p addr plus @p size is not
 *   less than @p addr, is greater than @p{POK_PARTITION_MEMORY_BASE} plus
 *   @p heap_end of the space and is not greater than
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p size_total of the space, and @p addr
 *   is not less than @p{POK_PARTITION_MEMORY_BASE} plus @p size_total minus
 *   @p size_stack_used of the space, @p x86_64_check_access() shall return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_UACCESS_X86_64_CHECK_ACCESS_01}
 * - @llrid{LLRQ_UACCESS_X86_64_CHECK_ACCESS_05}: If @p addr plus @p size is not
 *   less than @p addr, is greater than @p{POK_PARTITION_MEMORY_BASE} plus
 *   @p heap_end of the space and is not greater than
 *   @p{POK_PARTITION_MEMORY_BASE} plus @p size_total of the space, and @p addr
 *   is less than @p{POK_PARTITION_MEMORY_BASE} plus @p size_total minus
 *   @p size_stack_used of the space, @p x86_64_check_access() shall return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_UACCESS_X86_64_CHECK_ACCESS_02}
 * - @llrid{LLRQ_UACCESS_X86_64_CHECK_ACCESS_06}: If @p addr plus @p size is not
 *   less than @p addr, is greater than @p{POK_PARTITION_MEMORY_BASE} plus
 *   @p heap_end of the space and is greater than @p{POK_PARTITION_MEMORY_BASE}
 *   plus @p size_total of the space, @p x86_64_check_access() shall return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_UACCESS_X86_64_CHECK_ACCESS_02}
 *
 * @design
 * 1. Set @p{start} to @p{(uintptr_t)addr}.
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_01},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_02},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_03},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_04},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_05},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_06}
 * 2. Set @p end to @p{start + size}.
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_01},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_02},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_03},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_04},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_05},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_06}
 * 3. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_02},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_03},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_04},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_05},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_06}
 * 4. If @p end is less than @p{start}:
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_01}
 *    1. Return @p{FALSE}.
 * 5. If @p end is less than or equal to
 *    @p{(space->heap_end + POK_PARTITION_MEMORY_BASE)}:
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_02},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_03}
 *    1. Return @p{(start >= POK_PARTITION_MEMORY_BASE)}.
 * 6. Otherwise, if @p end is less than or equal to
 *    @p{(POK_PARTITION_MEMORY_BASE + space->size_total)}:
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_04},
 *    @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_05}
 *    1. Return @p{(start >= (POK_PARTITION_MEMORY_BASE + space->size_total -}
 *       @p{space->size_stack_used))}.
 * 7. Otherwise: @llrref{LLRQ_UACCESS_X86_64_CHECK_ACCESS_06}
 *    1. Return @p{FALSE}.
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.6 deviation (this file): user-space addresses are
 * checked against the partition's memory as integers, and translated to
 * kernel addresses by integer arithmetic.
 */
static pok_bool_t x86_64_check_access(const void* JET_USER addr, size_t size,
    jet_space_id space_id)
{
    assert(space_id != 0U);
    assert(size != 0U);

    uintptr_t start = (uintptr_t)addr;
    uintptr_t end = start + size;

    ja_x86_64_space_t* space = &ja_spaces[space_id - 1U];

    /*
     * Currently, there are 2 segments accessible to user:
     * 1. [POK_PARTITION_MEMORY_BASE; POK_PARTITION_MEMORY_BASE + space->heap_end)
     *    code,data and heap
     * 2. [POK_PARTITION_MEMORY_BASE + space->size_total - space->size_stack_used; POK_PARTITION_MEMORY_BASE + space->size_total)
     *    stacks
     */

    if(end < start) {
        return FALSE; // Segments doesn't cross NULL.
    }

    if(end <= (space->heap_end + POK_PARTITION_MEMORY_BASE))
    {
        return (start >= POK_PARTITION_MEMORY_BASE);
    }
    else if(end <= (POK_PARTITION_MEMORY_BASE + space->size_total))
    {
        return (start >= (POK_PARTITION_MEMORY_BASE + space->size_total
                          - space->size_stack_used));
    }
    else
    {
        return FALSE;
    }
}

/**
 * @funcname user_space_shift
 *
 * @description
 * Returns the difference between a space's user addresses and their kernel
 * addresses (the kernel's identity mapping of RAM).
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space (not 0).}
 * @endtable
 *
 * @return The difference.
 *
 * @globals
 * @table
 * @row{ja_spaces, ja_x86_64_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_x86_64_space_t *, The space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_USER_SPACE_SHIFT_01}: @p user_space_shift() shall give
 *   the difference between the user addresses of a space and the kernel
 *   addresses of its memory.
 *   @traced_from{SRQ_JET_MEM_006}
 *   @traces_to{LLRQ_UACCESS_USER_SPACE_SHIFT_01}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_USER_SPACE_SHIFT_01}: @p user_space_shift() shall
 *   return @p{POK_PARTITION_MEMORY_BASE} minus @p phys_base of
 *   @p{ja_spaces[space_id - 1]}.
 *   @traced_from{HLRQ_UACCESS_USER_SPACE_SHIFT_01}
 *
 * @design
 * 1. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_UACCESS_USER_SPACE_SHIFT_01}
 * 2. Return @p{POK_PARTITION_MEMORY_BASE - space->phys_base}.
 *    @llrref{LLRQ_UACCESS_USER_SPACE_SHIFT_01}
 *
 * @calls
 * None.
 */
static uintptr_t user_space_shift(jet_space_id space_id)
{
    assert(space_id != 0U);
    ja_x86_64_space_t* space = &ja_spaces[space_id - 1U];

    return POK_PARTITION_MEMORY_BASE - space->phys_base;
}

/**
 * @funcname ja_user_to_kernel_space
 *
 * @description
 * Returns the kernel address of a user area, if it is accessible.
 *
 * @params
 * @table
 * @row{addr, void * JET_USER, [in] The user address.}
 * @row{size, size_t, [in] The size.}
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @return The kernel address, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_01}: If an area of a
 *   user space is accessible, @p ja_user_to_kernel_space() shall return its
 *   kernel address.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_01}
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_02}: If an area of a
 *   user space is not accessible, @p ja_user_to_kernel_space() shall return
 *   @p NULL.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_02}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_01}: If
 *   @p x86_64_check_access() returns true for @p addr, @p size and @p space_id,
 *   @p ja_user_to_kernel_space() shall return @p addr minus the result of
 *   @p user_space_shift() for @p space_id.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_01}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_02}: If
 *   @p x86_64_check_access() returns false for @p addr, @p size and
 *   @p space_id, @p ja_user_to_kernel_space() shall return NULL without calling
 *   @p user_space_shift().
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_02}
 *
 * @design
 * 1. If @p{x86_64_check_access(addr, size, space_id)} is true:
 *    @llrref{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_01}
 *    1. Return
 *       @p{(void* JET_KUSER)((uintptr_t)addr - user_space_shift(space_id))}.
 * 2. Otherwise: @llrref{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_SPACE_02}
 *    1. Return @p NULL.
 *
 * @calls
 * - x86_64_check_access()
 * - user_space_shift()
 */
void* JET_KUSER ja_user_to_kernel_space(void* JET_USER addr, size_t size,
    jet_space_id space_id)
{
    if(x86_64_check_access(addr, size, space_id)) {
       return (void* JET_KUSER)((uintptr_t)addr - user_space_shift(space_id));
    } else {
       return NULL;
    }
}

/**
 * @funcname ja_user_to_kernel_ro_space
 *
 * @description
 * Returns the kernel address of a user area for reading, if it is accessible.
 *
 * @params
 * @table
 * @row{addr, const void * JET_USER, [in] The user address.}
 * @row{size, size_t, [in] The size.}
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @return The kernel address, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_01}: If an area of a
 *   user space may be read, @p ja_user_to_kernel_ro_space() shall return its
 *   kernel address.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_01}
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_02}: If an area of a
 *   user space may not be read, @p ja_user_to_kernel_ro_space() shall return
 *   @p NULL.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_02}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_01}: If
 *   @p x86_64_check_access() returns true for @p addr, @p size and @p space_id,
 *   @p ja_user_to_kernel_ro_space() shall return @p addr minus the result of
 *   @p user_space_shift() for @p space_id.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_01}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_02}: If
 *   @p x86_64_check_access() returns false for @p addr, @p size and
 *   @p space_id, @p ja_user_to_kernel_ro_space() shall return NULL without
 *   calling @p user_space_shift().
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_02}
 *
 * @design
 * 1. If @p{x86_64_check_access(addr, size, space_id)} is true:
 *    @llrref{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_01}
 *    1. Return @p{(const void* JET_KUSER)((uintptr_t)addr -}
 *       @p{user_space_shift(space_id))}.
 * 2. Otherwise: @llrref{LLRQ_UACCESS_X86_64_JA_USER_TO_KERNEL_RO_SPACE_02}
 *    1. Return @p NULL.
 *
 * @calls
 * - x86_64_check_access()
 * - user_space_shift()
 */
const void* JET_KUSER ja_user_to_kernel_ro_space(const void* JET_USER addr,
    size_t size, jet_space_id space_id)
{
    if(x86_64_check_access(addr, size, space_id)) {
       return (const void* JET_KUSER)((uintptr_t)addr
                                      - user_space_shift(space_id));
    } else {
       return NULL;
    }
}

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
 * @row{ja_spaces, ja_x86_64_space_t[], The memory spaces of the partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{space, ja_x86_64_space_t *, The space}
 * @row{start, uintptr_t, The address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01}: If a user address lies
 *   in the code and data of a space, where code may be executed,
 *   @p ja_check_access_exec() shall return true.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01}
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}: If a user address does
 *   not lie in the code and data of a space, @p ja_check_access_exec() shall
 *   return false.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01}: If @p addr is less
 *   than @p{POK_PARTITION_MEMORY_BASE} plus @p size_normal of
 *   @p{ja_spaces[space_id - 1]} and is not less than
 *   @p{POK_PARTITION_MEMORY_BASE}, @p ja_check_access_exec() shall return true.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}: If @p addr is not less
 *   than @p{POK_PARTITION_MEMORY_BASE} plus @p size_normal of
 *   @p{ja_spaces[space_id - 1]}, or is less than @p{POK_PARTITION_MEMORY_BASE},
 *   @p ja_check_access_exec() shall return false.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}
 *
 * @design
 * 1. Set @p{start} to @p{(uintptr_t)addr}.
 *    @llrref{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}
 * 2. Set @p space to the address of @p{ja_spaces[space_id - 1U]}.
 *    @llrref{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}
 * 3. Return @p{(start < (POK_PARTITION_MEMORY_BASE + space->size_normal)) &&
 *    (start >=} @p{POK_PARTITION_MEMORY_BASE)}.
 *    @llrref{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_CHECK_ACCESS_EXEC_02}
 *
 * @calls
 * None.
 */
pok_bool_t ja_check_access_exec(void* JET_USER addr, jet_space_id space_id)
{
    assert(space_id != 0U);

    uintptr_t start = (uintptr_t)addr;

    ja_x86_64_space_t* space = &ja_spaces[space_id - 1U];

    /*
     * Only single segment could be executed by user:
     *   [POK_PARTITION_MEMORY_BASE; POK_PARTITION_MEMORY_BASE + space->size_normal)
     *    code and data
     */

    return (start < (POK_PARTITION_MEMORY_BASE + space->size_normal))
        && (start >= POK_PARTITION_MEMORY_BASE);
}

#ifdef POK_NEEDS_GDB

/**
 * @funcname x86_64_is_kernel_area
 *
 * @description
 * Tells whether GDB may access the kernel memory [addr, addr + size): the
 * kernel image, its heap and stacks lie below the partitions' memory.
 *
 * @params
 * @table
 * @row{addr, uintptr_t, [in] The address.}
 * @row{size, size_t, [in] The size.}
 * @endtable
 *
 * @return TRUE if it is.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, uintptr_t, The end of the area}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_IS_KERNEL_AREA_01}: If an area of the memory of
 *   the kernel is not empty, does not wrap around and lies below the memory of
 *   the partitions, @p x86_64_is_kernel_area() shall return true, so that the
 *   debugger may access it.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_01}
 * - @hlrid{HLRQ_UACCESS_X86_64_IS_KERNEL_AREA_02}: If an area of the memory of
 *   the kernel is empty, wraps around, or does not lie below the memory of the
 *   partitions, @p x86_64_is_kernel_area() shall return false.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_02}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_01}: If @p size is not 0, and
 *   @p addr plus @p size is greater than @p addr and is not greater than
 *   @p{POK_PARTITION_MEMORY_PHYS_START}, @p x86_64_is_kernel_area() shall
 *   return true.
 *   @traced_from{HLRQ_UACCESS_X86_64_IS_KERNEL_AREA_01}
 * - @llrid{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_02}: If @p size is 0, or @p addr
 *   plus @p size is not greater than @p addr, or @p addr plus @p size is
 *   greater than @p{POK_PARTITION_MEMORY_PHYS_START},
 *   @p x86_64_is_kernel_area() shall return false.
 *   @traced_from{HLRQ_UACCESS_X86_64_IS_KERNEL_AREA_02}
 *
 * @design
 * 1. Set @p end to @p{addr + size}.
 *    @llrref{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_01},
 *    @llrref{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_02}
 * 2. Return @p{(size != 0U) && (end > addr) && (end <=}
 *    @p{POK_PARTITION_MEMORY_PHYS_START)}.
 *    @llrref{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_01},
 *    @llrref{LLRQ_UACCESS_X86_64_IS_KERNEL_AREA_02}
 *
 * @calls
 * None.
 */
static pok_bool_t x86_64_is_kernel_area(uintptr_t addr, size_t size)
{
    uintptr_t end = addr + size;

    return (size != 0U) && (end > addr)
        && (end <= POK_PARTITION_MEMORY_PHYS_START);
}

/**
 * @funcname ja_addr_to_gdb
 *
 * @description
 * Returns the kernel address of memory that GDB writes: kernel memory (space 0)
 * or a user area.
 *
 * @params
 * @table
 * @row{addr, uintptr_t, [in] The address.}
 * @row{size, size_t, [in] The size.}
 * @row{space_id, jet_space_id, [in] The space, or 0 for the kernel.}
 * @endtable
 *
 * @return The kernel address, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{res, void *, The kernel address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01}: If the memory that the
 *   debugger writes is in the kernel (space 0) or is a non-empty accessible
 *   area of a user space, @p ja_addr_to_gdb() shall return its kernel address.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01,
 *     LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_03}
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02}: If the memory that the
 *   debugger writes is outside the kernel (space 0), or is an empty or
 *   inaccessible area of a user space, @p ja_addr_to_gdb() shall return
 *   @p NULL.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02,
 *     LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_03,
 *     LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_04}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01}: If @p space_id is 0 and
 *   @p x86_64_is_kernel_area() returns true for @p addr and @p size,
 *   @p ja_addr_to_gdb() shall return @p addr as a pointer.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02}: If @p space_id is 0 and
 *   @p x86_64_is_kernel_area() returns false for @p addr and @p size,
 *   @p ja_addr_to_gdb() shall return NULL.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_03}: If @p space_id is not 0 and
 *   @p size is not 0, @p ja_addr_to_gdb() shall return the result of
 *   @p ja_user_to_kernel_space() for @p addr, @p size and @p space_id.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01,
 *     HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_04}: If @p space_id is not 0 and
 *   @p size is 0, @p ja_addr_to_gdb() shall return NULL without calling
 *   @p ja_user_to_kernel_space().
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02}
 *
 * @design
 * 1. Set @p res to @p NULL. @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_04}
 * 2. If @p space_id is equal to @p{0U}:
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02}
 *    1. If @p{x86_64_is_kernel_area(addr, size)} is true:
 *       1. Set @p res to @p{(void*)addr}.
 *          @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01}
 * 3. Otherwise, if @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_03},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_04}
 *    1. Call @p ja_user_to_kernel_space() with the arguments
 *       @p{(void* JET_USER)addr}, @p size and @p space_id, and store the result
 *       in @p res. @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_03}
 * 4. Return @p res. @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_02},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_03},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_04}
 *
 * @calls
 * - x86_64_is_kernel_area()
 * - ja_user_to_kernel_space()
 */
void* ja_addr_to_gdb(uintptr_t addr, size_t size, jet_space_id space_id)
{
    void* res = NULL;

    if(space_id == 0U)
    {
        // The kernel maps its memory one-to-one.
        if(x86_64_is_kernel_area(addr, size)) {
            res = (void*)addr;
        }
    }
    else if(size != 0U)
    {
        res = ja_user_to_kernel_space((void* JET_USER)addr, size, space_id);
    }
    else
    {
        // Empty area: nothing to access.
    }

    return res;
}

/**
 * @funcname ja_addr_to_gdb_ro
 *
 * @description
 * Returns the kernel address of memory that GDB reads: kernel memory (space 0)
 * or a user area.
 *
 * @params
 * @table
 * @row{addr, uintptr_t, [in] The address.}
 * @row{size, size_t, [in] The size.}
 * @row{space_id, jet_space_id, [in] The space, or 0 for the kernel.}
 * @endtable
 *
 * @return The kernel address, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{res, const void *, The kernel address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01}: If the memory that the
 *   debugger reads is in the kernel (space 0) or is a non-empty accessible area
 *   of a user space, @p ja_addr_to_gdb_ro() shall return its kernel address.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01,
 *     LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_03}
 * - @hlrid{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02}: If the memory that the
 *   debugger reads is outside the kernel (space 0), or is an empty or
 *   inaccessible area of a user space, @p ja_addr_to_gdb_ro() shall return
 *   @p NULL.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02,
 *     LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_03,
 *     LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_04}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01}: If @p space_id is 0 and
 *   @p x86_64_is_kernel_area() returns true for @p addr and @p size,
 *   @p ja_addr_to_gdb_ro() shall return @p addr as a pointer.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02}: If @p space_id is 0 and
 *   @p x86_64_is_kernel_area() returns false for @p addr and @p size,
 *   @p ja_addr_to_gdb_ro() shall return NULL.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_03}: If @p space_id is not 0
 *   and @p size is not 0, @p ja_addr_to_gdb_ro() shall return the result of
 *   @p ja_user_to_kernel_ro_space() for @p addr, @p size and @p space_id.
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01,
 *     HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02}
 * - @llrid{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_04}: If @p space_id is not 0
 *   and @p size is 0, @p ja_addr_to_gdb_ro() shall return NULL without calling
 *   @p ja_user_to_kernel_ro_space().
 *   @traced_from{HLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02}
 *
 * @design
 * 1. Set @p res to @p NULL. @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_04}
 * 2. If @p space_id is equal to @p{0U}:
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02}
 *    1. If @p{x86_64_is_kernel_area(addr, size)} is true:
 *       1. Set @p res to @p{(const void*)addr}.
 *          @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01}
 * 3. Otherwise, if @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_03},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_04}
 *    1. Call @p ja_user_to_kernel_ro_space() with the arguments
 *       @p{(const void* JET_USER)addr}, @p size and @p space_id, and store the
 *       result in @p res. @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_03}
 * 4. Return @p res. @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_01},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_02},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_03},
 *    @llrref{LLRQ_UACCESS_X86_64_JA_ADDR_TO_GDB_RO_04}
 *
 * @calls
 * - x86_64_is_kernel_area()
 * - ja_user_to_kernel_ro_space()
 */
const void* ja_addr_to_gdb_ro(uintptr_t addr, size_t size,
    jet_space_id space_id)
{
    const void* res = NULL;

    if(space_id == 0U)
    {
        // The kernel maps its memory one-to-one.
        if(x86_64_is_kernel_area(addr, size)) {
            res = (const void*)addr;
        }
    }
    else if(size != 0U)
    {
        res = ja_user_to_kernel_ro_space((const void* JET_USER)addr, size,
            space_id);
    }
    else
    {
        // Empty area: nothing to access.
    }

    return res;
}

#endif /* POK_NEEDS_GDB */
