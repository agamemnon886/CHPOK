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
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: name
 * parameters are const (they are only read), so callers can pass string
 * literals.
 *
 * Modified by Kirill Brazhnikov, 2026-11-07: the kernel's memory block
 * mode is converted to MEMORY_BLOCK_MODE_TYPE explicitly.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: moved from libpok/arinc653/ to
 * libpok/libarinc653/.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the services map the error numbers
 * of POSIX that the kernel returns (<errno.h>), instead of the POK_ERRNO_*
 * codes, to the same return codes of ARINC 653; the results of the kernel are
 * int32_t instead of pok_ret_e.
 */

/**
 * @file
 * The ARINC 653 service GET_MEMORY_BLOCK_STATUS.
 */

#include <config.h>
#include <arinc653/memblocks.h>
#include <core/syscall.h>
#include <uapi/memblock_types.h>



/**
 * @funcname GET_MEMORY_BLOCK_STATUS
 *
 * @description
 * Returns the status of a memory block by name (ARINC 653 service): its
 * address, access mode and size.
 *
 * @params
 * @table
 * @row{MEMORY_BLOCK_NAME, const MEMORY_BLOCK_NAME_TYPE, [in] The name.}
 * @row{MEMORY_BLOCK_STATUS, MEMORY_BLOCK_STATUS_TYPE *, [out] Where the status
 *   is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_CONFIG.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @row{mb_status, jet_memory_block_status_t, The kernel's status of the block}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p pok_memory_block_get_status() with the arguments
 *    @p MEMORY_BLOCK_NAME and the address of @p mb_status, and store the result
 *    in @p core_ret.
 * 2. If @p core_ret is not equal to @p{EOK}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 * 3. Otherwise:
 *    1. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *    2. Set @p{MEMORY_BLOCK_STATUS->MEMORY_BLOCK_ADDR} to
 *       @p{(void *)mb_status.addr}.
 *    3. If @p mb_status.mode is equal to @p{JET_MEMORY_BLOCK_READ_WRITE}:
 *       1. Set @p{MEMORY_BLOCK_STATUS->MEMORY_BLOCK_MODE} to @p{MB_READ_WRITE}.
 *    4. Otherwise:
 *       1. Set @p{MEMORY_BLOCK_STATUS->MEMORY_BLOCK_MODE} to @p{MB_READ}.
 *    5. Set @p{MEMORY_BLOCK_STATUS->MEMORY_BLOCK_SIZE} to @p mb_status.size.
 *
 * @calls
 * - pok_memory_block_get_status()
 */
void GET_MEMORY_BLOCK_STATUS (
        /*in */ const MEMORY_BLOCK_NAME_TYPE   MEMORY_BLOCK_NAME,
        /*out*/ MEMORY_BLOCK_STATUS_TYPE *MEMORY_BLOCK_STATUS,
        /*out*/ RETURN_CODE_TYPE         *RETURN_CODE)
{
    int32_t core_ret;
    jet_memory_block_status_t mb_status;


    core_ret = pok_memory_block_get_status(MEMORY_BLOCK_NAME,
        &mb_status);




    if (core_ret != EOK) {
        *RETURN_CODE = INVALID_CONFIG;
    } else {
        *RETURN_CODE = NO_ERROR;
        /* MISRA C:2025 Rule 11.6 deviation: the kernel reports the address of
         * the block as an integer. */
        MEMORY_BLOCK_STATUS->MEMORY_BLOCK_ADDR = (void *)mb_status.addr;
        if (mb_status.mode == JET_MEMORY_BLOCK_READ_WRITE) {
            MEMORY_BLOCK_STATUS->MEMORY_BLOCK_MODE = MB_READ_WRITE;
        } else {
            MEMORY_BLOCK_STATUS->MEMORY_BLOCK_MODE = MB_READ;
        }
        MEMORY_BLOCK_STATUS->MEMORY_BLOCK_SIZE = mb_status.size;
    }

}
