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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the high level requirements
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
 * Access to user space from kernel space: the kernel addresses of the
 * current partition's memory, checked against its space.
 */

#include <core/uaccess.h>
#include <core/partition.h>

/**
 * @funcname jet_user_to_kernel
 *
 * @description
 * Returns the kernel address of user memory that the kernel may read and write
 * for the current partition.
 *
 * @params
 * @table
 * @row{addr, void * JET_USER, [in] The user address.}
 * @row{size, size_t, [in] The size of the memory.}
 * @endtable
 *
 * @return The kernel address, or NULL if the partition can't write all of it.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_JET_USER_TO_KERNEL_01}: @p jet_user_to_kernel() shall
 *   give the kernel address of an area of user memory that the current
 *   partition may read and write, and NULL for any other area.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_JET_USER_TO_KERNEL_01}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_JET_USER_TO_KERNEL_01}: @p jet_user_to_kernel() shall
 *   return the result of @p ja_user_to_kernel_space() for the area and the
 *   space of the current partition.
 *   @traced_from{HLRQ_UACCESS_JET_USER_TO_KERNEL_01}
 *
 * @design
 * 1. Call @p ja_user_to_kernel_space() with the arguments @p addr, @p size and
 *    @p{current_partition->space_id}, and return its result.
 *    @llrref{LLRQ_UACCESS_JET_USER_TO_KERNEL_01}
 *
 * @calls
 * - ja_user_to_kernel_space()
 */
void* JET_KUSER jet_user_to_kernel(void* JET_USER addr, size_t size)
{
    return ja_user_to_kernel_space(addr, size, current_partition->space_id);
}

/**
 * @funcname jet_user_to_kernel_ro
 *
 * @description
 * Returns the kernel address of user memory that the kernel may read for the
 * current partition.
 *
 * @params
 * @table
 * @row{addr, const void * JET_USER, [in] The user address.}
 * @row{size, size_t, [in] The size of the memory.}
 * @endtable
 *
 * @return The kernel address, or NULL if the partition can't read all of it.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_JET_USER_TO_KERNEL_RO_01}: @p jet_user_to_kernel_ro()
 *   shall give the kernel address of an area of user memory that the current
 *   partition may read, and NULL for any other area.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_015}
 *   @traces_to{LLRQ_UACCESS_JET_USER_TO_KERNEL_RO_01}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_JET_USER_TO_KERNEL_RO_01}: @p jet_user_to_kernel_ro()
 *   shall return the result of @p ja_user_to_kernel_ro_space() for the area and
 *   the space of the current partition.
 *   @traced_from{HLRQ_UACCESS_JET_USER_TO_KERNEL_RO_01}
 *
 * @design
 * 1. Call @p ja_user_to_kernel_ro_space() with the arguments @p addr, @p size
 *    and @p{current_partition->space_id}, and return its result.
 *    @llrref{LLRQ_UACCESS_JET_USER_TO_KERNEL_RO_01}
 *
 * @calls
 * - ja_user_to_kernel_ro_space()
 */
const void* JET_KUSER jet_user_to_kernel_ro(const void* JET_USER addr,
                                            size_t size)
{
    return ja_user_to_kernel_ro_space(addr, size, current_partition->space_id);
}

/**
 * @funcname jet_check_access_exec
 *
 * @description
 * Tells whether a user address may hold code that the current partition can
 * execute (an additional check of entry points; the kernel doesn't access the
 * address).
 *
 * @params
 * @table
 * @row{addr, void * JET_USER, [in] The user address.}
 * @endtable
 *
 * @return TRUE if it may be executable code of the partition.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_01}: If a user address may hold
 *   code that the current partition can execute, @p jet_check_access_exec()
 *   shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_01}
 * - @hlrid{HLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_02}: If a user address cannot
 *   hold code that the current partition can execute,
 *   @p jet_check_access_exec() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_MEM_007}
 *   @traces_to{LLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_01}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_01}: @p jet_check_access_exec()
 *   shall return the result of @p ja_check_access_exec() for the address and
 *   the space of the current partition.
 *   @traced_from{HLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_01,
 *     HLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_02}
 *
 * @design
 * 1. Call @p ja_check_access_exec() with the arguments @p addr and
 *    @p{current_partition->space_id}, and return its result.
 *    @llrref{LLRQ_UACCESS_JET_CHECK_ACCESS_EXEC_01}
 *
 * @calls
 * - ja_check_access_exec()
 */
pok_bool_t jet_check_access_exec(void* JET_USER addr)
{
    return ja_check_access_exec(addr, current_partition->space_id);
}

/**
 * @funcname pok_copy_name_to_user
 *
 * @description
 * Copies a name (at most MAX_NAME_LENGTH characters, up to its NUL) to user
 * memory that the caller has checked.
 *
 * @params
 * @table
 * @row{to, char *, [out] The destination.}
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int32_t, The index of the character}
 * @row{null_found, pok_bool_t, Whether the NUL was copied}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_UACCESS_POK_COPY_NAME_TO_USER_01}: @p pok_copy_name_to_user()
 *   shall copy a name to user memory that the caller has checked, up to and
 *   including its NUL, and never more than @p{MAX_NAME_LENGTH} characters.
 *   @traced_from{SRQ_JET_THR_003, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_UACCESS_POK_COPY_NAME_TO_USER_01}
 *
 * @llr
 * - @llrid{LLRQ_UACCESS_POK_COPY_NAME_TO_USER_01}: @p pok_copy_name_to_user()
 *   shall copy the characters one by one and stop after the NUL character or
 *   after @p{MAX_NAME_LENGTH} characters, whichever comes first.
 *   @traced_from{HLRQ_UACCESS_POK_COPY_NAME_TO_USER_01}
 *
 * @design
 * 1. Set @p null_found to @p{FALSE}.
 *    @llrref{LLRQ_UACCESS_POK_COPY_NAME_TO_USER_01}
 * 2. Set @p i to @p 0; then while @p null_found is false and @p i is less than
 *    @p{MAX_NAME_LENGTH}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_UACCESS_POK_COPY_NAME_TO_USER_01}
 *    1. Set @p{to[i]} to @p{name[i]}.
 *    2. If @p{name[i]} is equal to @p{'\0'}:
 *       1. Set @p null_found to @p{TRUE}.
 *
 * @calls
 * None.
 */
void pok_copy_name_to_user(char* to, const char* name)
{
    pok_bool_t null_found = FALSE;

    for(int32_t i = 0; !null_found && (i < MAX_NAME_LENGTH); i++)
    {
        to[i] = name[i];
        if(name[i] == '\0') {
            null_found = TRUE;
        }
    }
}
