/*
 *                               POK header
 *
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team
 *
 * This file also incorporates work covered by the following
 * copyright and license notice:
 *
 *  Copyright (C) 2013-2014 Maxim Malkov, ISPRAS <malkov@ispras.ru>
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * Created by julien on Thu Jan 15 23:34:13 2009
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: lock level is passed with
 * the type the kernel expects (64-bit support).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: CREATE_PROCESS checks the
 * BASE_PRIORITY range before narrowing it to the kernel's 8-bit type, so an
 * out-of-range priority returns INVALID_PARAM instead of wrapping around.
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: added the ARINC 653P1-4
 * multicore services INITIALIZE_PROCESS_CORE_AFFINITY,
 * GET_MY_PROCESSOR_CORE_ID and GET_MY_INDEX.
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: SET_PRIORITY of a process
 * that owns a mutex changes only its retained priority (priority ceiling
 * protocol) and rejects process IDs above the number of threads instead of
 * wrapping them to another process; LOCK_PREEMPTION and UNLOCK_PREEMPTION
 * record the holder of the preemption lock for GET_PROCESS_MUTEX_STATE.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; operands of the
 * same essential type; deviations are documented where a guideline can't
 * be followed; SET_PRIORITY() of a mutex owner goes through the mutex
 * code (see mutex.c).
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of mixed
 * precedence are parenthesized. Long lines are wrapped at 80 columns. The
 * parameters have the names of the declarations in <arinc653/process.h> (Rule
 * 8.3); the Rule 3.1 comment is removed (MISRA C:2025 allows a double slash in
 * a URI).
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: name
 * parameters are const (they are only read), so callers can pass string
 * literals.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros MAP_ERROR() and
 * MAP_ERROR_DEFAULT() are moved to libpok/include/arinc653/arincutils.h,
 * CHECK_PROCESS_ID() and MAP_STATUS() to libpok/include/arinc653/arincutils.h.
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
 * int32_t instead of pok_ret_e. A code of two meanings has a case for each of
 * its error numbers.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the services refuse a PROCESS_ID
 * that is too large or less than 0 with INVALID_PARAM (CHECK_PROCESS_ID(), now
 * also in GET_PROCESS_STATUS). They narrowed it to the thread ID of the kernel,
 * which has 8 bits: STOP() with the identifier of a process plus 256 stopped
 * this process.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: CREATE_PROCESS() leaves the memory
 * for the stack to the kernel (stack_addr).
 */

/**
 * @file
 * ARINC 653 process services: process IDs and status, creation, priority,
 * suspension, start and stop, preemption locking, and the multicore
 * services (ARINC 653P1-4) on JetOS's single core.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_PROCESS

#include <core/dependencies.h>

#include <core/thread.h>
#include <arinc653/arincutils.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <string.h>
#include <utils.h>
#include <core/partition.h>

#include <kernel_shared_data.h>
#include "mutex.h"
#include <core/assert_os.h>

pok_thread_id_t arinc_preemption_lock_holder = JET_THREAD_ID_NONE;

/**
 * @funcname GET_PROCESS_ID
 *
 * @description
 * Returns the ID of a process by name (ARINC 653 service).
 *
 * @params
 * @table
 * @row{PROCESS_NAME, const PROCESS_NAME_TYPE, [in] The name.}
 * @row{PROCESS_ID, PROCESS_ID_TYPE *, [out] Where the ID is stored (the kernel
 *   thread ID plus 1).}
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
 * @row{id, pok_thread_id_t, The kernel thread ID}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p pok_thread_find() with the arguments @p PROCESS_NAME and the
 *    address of @p id, and store the result in @p core_ret.
 * 2. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{*PROCESS_ID} to @p{(PROCESS_ID_TYPE) id + 1}.
 *    2. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 * 3. Otherwise:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *
 * @calls
 * - pok_thread_find()
 */
void GET_PROCESS_ID(
    const PROCESS_NAME_TYPE PROCESS_NAME,
    PROCESS_ID_TYPE   *PROCESS_ID,
    RETURN_CODE_TYPE  *RETURN_CODE)
{
    pok_thread_id_t id;
    int32_t core_ret;

    core_ret = pok_thread_find(PROCESS_NAME, &id);

    if (core_ret == EOK) {
        *PROCESS_ID = (PROCESS_ID_TYPE) id + 1;
        *RETURN_CODE = NO_ERROR;
    } else {
        *RETURN_CODE = INVALID_CONFIG;
    }
}

/**
 * @funcname GET_MY_ID
 *
 * @description
 * Returns the ID of the current process (ARINC 653 service); the main process
 * and the error handler have none.
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE *, [out] Where the ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_MODE.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p kshd.partition_mode is not equal to @p{POK_PARTITION_MODE_NORMAL}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 * 2. Otherwise, if @p kshd.current_thread_id is equal to
 *    @p{kshd.error_thread_id}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 * 3. Otherwise:
 *    1. Set @p{*PROCESS_ID} to @p{kshd.current_thread_id + 1U}.
 *    2. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * None.
 */
void GET_MY_ID (PROCESS_ID_TYPE   *PROCESS_ID,
		RETURN_CODE_TYPE  *RETURN_CODE )
{
    if(kshd.partition_mode != POK_PARTITION_MODE_NORMAL)
    {
        // Main thread has no id.
        *RETURN_CODE = INVALID_MODE;
    }
    else if(kshd.current_thread_id == kshd.error_thread_id)
    {
        // Error thread has no id.
        *RETURN_CODE = INVALID_MODE;
    }
    else
    {
        *PROCESS_ID = kshd.current_thread_id + 1U;
        *RETURN_CODE = NO_ERROR;
    }
}

/**
 * @funcname GET_PROCESS_STATUS
 *
 * @description
 * Returns the status of a process (ARINC 653 service): its attributes, state,
 * current priority and deadline time.
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{PROCESS_STATUS, PROCESS_STATUS_TYPE *, [out] Where the status is
 *   stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @row{status, pok_thread_status_t, The kernel's status of the thread}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p CHECK_PROCESS_ID().
 * 2. Do nothing.
 * 3. Call @p pok_thread_get_status() with the arguments @p{PROCESS_ID - 1},
 *    @p{PROCESS_STATUS->ATTRIBUTES.NAME}, the address of
 *    @p{PROCESS_STATUS->ATTRIBUTES.ENTRY_POINT} and the address of @p status,
 *    and store the result in @p core_ret.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 * 5. If @p core_ret is not equal to @p{EOK}:
 *    1. Return.
 * 6. Set @p{PROCESS_STATUS->DEADLINE_TIME} to @p status.deadline_time.
 * 7. Depending on @p{status.state}:
 *    1. Case @p{MAP_STATUS(POK_STATE_STOPPED, DORMANT)}:
 *       1. Use the macro @p MAP_STATUS() with the arguments
 *          @p{POK_STATE_STOPPED} and @p{DORMANT}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_STATUS(POK_STATE_RUNNABLE, READY)}:
 *       1. Use the macro @p MAP_STATUS() with the arguments
 *          @p{POK_STATE_RUNNABLE} and @p{READY}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_STATUS(POK_STATE_WAITING, WAITING)}:
 *       1. Use the macro @p MAP_STATUS() with the arguments
 *          @p{POK_STATE_WAITING} and @p{WAITING}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_STATUS(POK_STATE_RUNNING, RUNNING)}:
 *       1. Use the macro @p MAP_STATUS() with the arguments
 *          @p{POK_STATE_RUNNING} and @p{RUNNING}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Check that @p{FALSE} holds (assert_os: stop otherwise).
 *       2. Leave the switch.
 * 8. Set @p{PROCESS_STATUS->ATTRIBUTES.BASE_PRIORITY} to
 *    @p status.attributes.priority.
 * 9. If @p status.attributes.deadline is equal to @p{DEADLINE_SOFT}:
 *    1. Set @p{PROCESS_STATUS->ATTRIBUTES.DEADLINE} to @p{SOFT}.
 * 10. Otherwise:
 *     1. Set @p{PROCESS_STATUS->ATTRIBUTES.DEADLINE} to @p{HARD}.
 * 11. Set @p{PROCESS_STATUS->CURRENT_PRIORITY} to @p status.current_priority.
 * 12. Set @p{PROCESS_STATUS->ATTRIBUTES.PERIOD} to @p status.attributes.period.
 * 13. Set @p{PROCESS_STATUS->ATTRIBUTES.TIME_CAPACITY} to
 *     @p status.attributes.time_capacity.
 * 14. Set @p{PROCESS_STATUS->ATTRIBUTES.STACK_SIZE} to
 *     @p status.attributes.stack_size.
 * 15. Set @p{PROCESS_STATUS->DEADLINE_TIME} to @p status.deadline_time.
 *
 * @calls
 * - pok_thread_get_status()
 * - assertion_os_fail()
 */
void GET_PROCESS_STATUS (
    PROCESS_ID_TYPE     PROCESS_ID,
    PROCESS_STATUS_TYPE *PROCESS_STATUS,
    RETURN_CODE_TYPE    *RETURN_CODE)
{
    pok_thread_status_t status;
    int32_t           core_ret;

    CHECK_PROCESS_ID();

    core_ret = pok_thread_get_status(PROCESS_ID - 1,
        PROCESS_STATUS->ATTRIBUTES.NAME,
        &PROCESS_STATUS->ATTRIBUTES.ENTRY_POINT,
        &status);

    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }

    if (core_ret != EOK) {
        return;
    }

    PROCESS_STATUS->DEADLINE_TIME = status.deadline_time;
    switch (status.state) {
        MAP_STATUS(POK_STATE_STOPPED, DORMANT);
        MAP_STATUS(POK_STATE_RUNNABLE, READY);
        MAP_STATUS(POK_STATE_WAITING, WAITING);
        MAP_STATUS(POK_STATE_RUNNING, RUNNING);
        default: assert_os(FALSE); break;   // the kernel has no other states
    }
    PROCESS_STATUS->ATTRIBUTES.BASE_PRIORITY = status.attributes.priority;
    if (status.attributes.deadline == DEADLINE_SOFT) {
        PROCESS_STATUS->ATTRIBUTES.DEADLINE = SOFT;
    } else {
        PROCESS_STATUS->ATTRIBUTES.DEADLINE = HARD;
    }
    PROCESS_STATUS->CURRENT_PRIORITY = status.current_priority;
    PROCESS_STATUS->ATTRIBUTES.PERIOD = status.attributes.period;
    PROCESS_STATUS->ATTRIBUTES.TIME_CAPACITY = status.attributes.time_capacity;
    PROCESS_STATUS->ATTRIBUTES.STACK_SIZE = status.attributes.stack_size;
    PROCESS_STATUS->DEADLINE_TIME = status.deadline_time;
}

/**
 * @funcname CREATE_PROCESS
 *
 * @description
 * Creates a process (ARINC 653 service): a kernel thread with its attributes;
 * the name must not be empty.
 *
 * @params
 * @table
 * @row{ATTRIBUTES, PROCESS_ATTRIBUTE_TYPE *, [in] The attributes: name, entry
 *   point, stack size, base priority, period, time capacity and deadline.}
 * @row{PROCESS_ID, PROCESS_ID_TYPE *, [out] Where its ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION (the name exists), INVALID_PARAM, INVALID_CONFIG or
 *   INVALID_MODE.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_attr, pok_thread_attr_t, The kernel's attributes}
 * @row{core_process_id, pok_thread_id_t, The kernel thread ID}
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{ATTRIBUTES->NAME[0]} is equal to @p{'\0'}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. If @p{ATTRIBUTES->BASE_PRIORITY} is less than @p{MIN_PRIORITY_VALUE} or
 *    @p{ATTRIBUTES->BASE_PRIORITY} is greater than @p{MAX_PRIORITY_VALUE}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 3. Set @p core_attr.priority to @p{(uint8_t) ATTRIBUTES->BASE_PRIORITY}.
 * 4. Set @p core_attr.period to @p{ATTRIBUTES->PERIOD}.
 * 5. If @p{ATTRIBUTES->DEADLINE} is equal to @p{SOFT}:
 *    1. Set @p core_attr.deadline to @p{DEADLINE_SOFT}.
 * 6. Otherwise, if @p{ATTRIBUTES->DEADLINE} is equal to @p{HARD}:
 *    1. Set @p core_attr.deadline to @p{DEADLINE_HARD}.
 * 7. Otherwise:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 8. Set @p core_attr.time_capacity to @p{ATTRIBUTES->TIME_CAPACITY}.
 * 9. Set @p core_attr.stack_size to @p{ATTRIBUTES->STACK_SIZE}.
 * 10. Set @p core_attr.stack_addr to @p NULL.
 * 11. Call @p pok_thread_create() with the arguments @p{ATTRIBUTES->NAME},
 *     @p{ATTRIBUTES->ENTRY_POINT}, the address of @p core_attr and the address
 *     of @p core_process_id, and store the result in @p core_ret.
 * 12. Depending on @p{core_ret}:
 *     1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments @p{EOK}
 *           and @p{NO_ERROR}.
 *        2. Leave the switch.
 *     2. Case @p{MAP_ERROR(EEXIST, NO_ACTION)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments
 *           @p{EEXIST} and @p{NO_ACTION}.
 *        2. Leave the switch.
 *     3. Case @p{MAP_ERROR(ERANGE, INVALID_PARAM)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments @p{ERANGE}
 *           and @p{INVALID_PARAM}.
 *        2. Leave the switch.
 *     4. Case @p{MAP_ERROR(EINVAL, INVALID_CONFIG)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments
 *           @p{EINVAL} and @p{INVALID_CONFIG}.
 *        2. Leave the switch.
 *     5. Case @p{MAP_ERROR(ENOMEM, INVALID_CONFIG)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments
 *           @p{ENOMEM} and @p{INVALID_CONFIG}.
 *        2. Leave the switch.
 *     6. Case @p{MAP_ERROR(EAGAIN, INVALID_CONFIG)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments
 *           @p{EAGAIN} and @p{INVALID_CONFIG}.
 *        2. Leave the switch.
 *     7. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *        1. Use the macro @p MAP_ERROR() with the arguments
 *           @p{EPERM} and @p{INVALID_MODE}.
 *        2. Leave the switch.
 *     8. Otherwise (default):
 *        1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *           @p{INVALID_PARAM}.
 *        2. Leave the switch.
 * 13. If @p core_ret is not equal to @p{EOK}:
 *     1. Return.
 * 14. Set @p{*PROCESS_ID} to @p{(PROCESS_ID_TYPE) core_process_id + 1}.
 *
 * @calls
 * - pok_thread_create()
 */
void CREATE_PROCESS (
    PROCESS_ATTRIBUTE_TYPE  *ATTRIBUTES,
    PROCESS_ID_TYPE         *PROCESS_ID,
    RETURN_CODE_TYPE        *RETURN_CODE)
{
    pok_thread_attr_t core_attr;
    int32_t         core_ret;
    pok_thread_id_t   core_process_id;

    if (ATTRIBUTES->NAME[0] == '\0') {
        // empty names are not allowed
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

    if ((ATTRIBUTES->BASE_PRIORITY < MIN_PRIORITY_VALUE) ||
        (ATTRIBUTES->BASE_PRIORITY > MAX_PRIORITY_VALUE)) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

    core_attr.priority = (uint8_t) ATTRIBUTES->BASE_PRIORITY;
    core_attr.period = ATTRIBUTES->PERIOD;
    if (ATTRIBUTES->DEADLINE == SOFT) {
        core_attr.deadline = DEADLINE_SOFT;
    } else if (ATTRIBUTES->DEADLINE == HARD) {
        core_attr.deadline = DEADLINE_HARD;
    } else {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }
    core_attr.time_capacity = ATTRIBUTES->TIME_CAPACITY;
    core_attr.stack_size = ATTRIBUTES->STACK_SIZE;
    core_attr.stack_addr = NULL;
    core_ret = pok_thread_create (ATTRIBUTES->NAME, ATTRIBUTES->ENTRY_POINT,
        &core_attr, &core_process_id);
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EEXIST, NO_ACTION);
        MAP_ERROR(ERANGE, INVALID_PARAM);
        MAP_ERROR(EINVAL, INVALID_CONFIG);
        MAP_ERROR(ENOMEM, INVALID_CONFIG);
        MAP_ERROR(EAGAIN, INVALID_CONFIG);
        MAP_ERROR(EPERM, INVALID_MODE);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }

    if (core_ret != EOK) {
        return;
    }

    *PROCESS_ID = (PROCESS_ID_TYPE) core_process_id + 1;
}

/**
 * @funcname STOP_SELF
 *
 * @description
 * Stops the current process (ARINC 653 service).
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
 * 1. Call @p pok_thread_stop().
 *
 * @calls
 * - pok_thread_stop()
 */
void STOP_SELF (void)
{
    (void) pok_thread_stop ();
}


/**
 * @funcname SET_PRIORITY
 *
 * @description
 * Sets the current priority of a process (ARINC 653 service); for the owner of
 * a mutex, the priority it gets when it releases the mutex.
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{priority, PRIORITY_TYPE, [in] The priority.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_MODE (a dormant process) or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p CHECK_PROCESS_ID().
 * 2. Do nothing.
 * 3. If @p priority is less than @p{MIN_PRIORITY_VALUE} or @p priority is
 *    greater than @p{MAX_PRIORITY_VALUE}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 4. Call @p arinc_mutex_set_priority() with the arguments @p{PROCESS_ID - 1}
 *    and @p priority, and store the result in @p core_ret.
 * 5. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EPERM} and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    3. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - arinc_mutex_set_priority()
 */
void SET_PRIORITY (
    PROCESS_ID_TYPE  PROCESS_ID,
    PRIORITY_TYPE    priority,
    RETURN_CODE_TYPE *RETURN_CODE)
{
    CHECK_PROCESS_ID();

    if ((priority < MIN_PRIORITY_VALUE) || (priority > MAX_PRIORITY_VALUE)) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

#ifdef POK_NEEDS_ARINC653_MUTEX
    int32_t core_ret = arinc_mutex_set_priority(PROCESS_ID - 1, priority);
#else
    int32_t core_ret = pok_thread_set_priority(PROCESS_ID - 1, priority);
#endif
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EPERM, INVALID_MODE);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname SUSPEND_SELF
 *
 * @description
 * Suspends the current process up to a time-out (ARINC 653 service).
 *
 * @params
 * @table
 * @row{TIME_OUT, SYSTEM_TIME_TYPE, [in] The time-out.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, TIMED_OUT, INVALID_MODE or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p pok_thread_suspend() with the address of @p TIME_OUT, and store
 *    the result in @p core_ret.
 * 2. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(ETIMEDOUT, TIMED_OUT)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ETIMEDOUT} and @p{TIMED_OUT}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{ENOTSUP} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(EDEADLK, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EDEADLK} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_thread_suspend()
 */
void SUSPEND_SELF (
    SYSTEM_TIME_TYPE TIME_OUT,
    RETURN_CODE_TYPE *RETURN_CODE)
{
    int32_t core_ret = pok_thread_suspend(&TIME_OUT);

    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(ETIMEDOUT, TIMED_OUT);
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR(EDEADLK, INVALID_MODE);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname SUSPEND
 *
 * @description
 * Suspends another process (ARINC 653 service).
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_MODE, NO_ACTION or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p CHECK_PROCESS_ID().
 * 2. Do nothing.
 * 3. Call @p pok_thread_suspend_target() with the argument @p{PROCESS_ID - 1},
 *    and store the result in @p core_ret.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{ENOTSUP} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EPERM} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(EALREADY, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EALREADY} and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_thread_suspend_target()
 */
void SUSPEND (
    PROCESS_ID_TYPE     PROCESS_ID,
    RETURN_CODE_TYPE    *RETURN_CODE)
{
    CHECK_PROCESS_ID();

    int32_t core_ret = pok_thread_suspend_target(PROCESS_ID - 1);
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR(EPERM, INVALID_MODE);
        MAP_ERROR(EALREADY, NO_ACTION);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname RESUME
 *
 * @description
 * Resumes a suspended process (ARINC 653 service).
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION, INVALID_MODE or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p CHECK_PROCESS_ID().
 * 2. Do nothing.
 * 3. Call @p pok_thread_resume() with the argument @p{PROCESS_ID - 1}, and
 *    store the result in @p core_ret.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EALREADY, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EALREADY} and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{ENOTSUP} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EPERM} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_thread_resume()
 */
void RESUME (
    PROCESS_ID_TYPE     PROCESS_ID,
    RETURN_CODE_TYPE    *RETURN_CODE)
{
    CHECK_PROCESS_ID();

    int32_t core_ret = pok_thread_resume(PROCESS_ID - 1);
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EALREADY, NO_ACTION);
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR(EPERM, INVALID_MODE);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname START
 *
 * @description
 * Starts a dormant process (ARINC 653 service): DELAYED_START with no delay.
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored (see
 *   DELAYED_START()).}
 * @endtable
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
 * 1. Call @p DELAYED_START() with the arguments @p PROCESS_ID, @p 0 and
 *    @p RETURN_CODE.
 *
 * @calls
 * - DELAYED_START()
 */
void START (
    PROCESS_ID_TYPE     PROCESS_ID,
    RETURN_CODE_TYPE    *RETURN_CODE)
{
    DELAYED_START(PROCESS_ID, 0, RETURN_CODE);
}

/**
 * @funcname STOP
 *
 * @description
 * Stops another process (ARINC 653 service).
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p CHECK_PROCESS_ID().
 * 2. Do nothing.
 * 3. Call @p pok_thread_stop_target() with the argument @p{PROCESS_ID - 1}, and
 *    store the result in @p core_ret.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EALREADY, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EALREADY} and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_thread_stop_target()
 */
void STOP(
    PROCESS_ID_TYPE     PROCESS_ID,
    RETURN_CODE_TYPE    *RETURN_CODE)
{
    CHECK_PROCESS_ID();

    int32_t core_ret = pok_thread_stop_target(PROCESS_ID - 1);
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EALREADY, NO_ACTION);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname DELAYED_START
 *
 * @description
 * Starts a dormant process after a delay (ARINC 653 service).
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{DELAY_TIME, SYSTEM_TIME_TYPE, [in] The delay.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p CHECK_PROCESS_ID().
 * 2. Do nothing.
 * 3. Call @p pok_thread_delayed_start() with the arguments @p{PROCESS_ID - 1}
 *    and the address of @p DELAY_TIME, and store the result in @p core_ret.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EALREADY, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EALREADY} and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_thread_delayed_start()
 */
void DELAYED_START(
    PROCESS_ID_TYPE   PROCESS_ID,
    SYSTEM_TIME_TYPE  DELAY_TIME,
    RETURN_CODE_TYPE *RETURN_CODE)
{
    CHECK_PROCESS_ID();

    int32_t core_ret = pok_thread_delayed_start(PROCESS_ID - 1, &DELAY_TIME);
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EALREADY, NO_ACTION);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname LOCK_PREEMPTION
 *
 * @description
 * Increases the preemption lock level of the partition (ARINC 653 service); the
 * current process holds the lock.
 *
 * @params
 * @table
 * @row{LOCK_LEVEL, LOCK_LEVEL_TYPE *, [in,out] Where the new lock level is
 *   stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION (not in NORMAL mode), INVALID_CONFIG (MAX_LOCK_LEVEL
 *   reached) or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_preemption_lock_holder, pok_thread_id_t, The process that holds
 *   the preemption lock, or JET_THREAD_ID_NONE}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{lock_level, int32_t, The lock level}
 * @row{ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p lock_level to @p{(int32_t)*LOCK_LEVEL}.
 * 2. Call @p pok_current_partition_inc_lock_level() with the address of
 *    @p lock_level, and store the result in @p ret.
 * 3. Set @p{*LOCK_LEVEL} to @p lock_level.
 * 4. If @p ret is equal to @p{EOK}:
 *    1. Set @p arinc_preemption_lock_holder to @p kshd.current_thread_id.
 * 5. Depending on @p{ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EPERM, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EPERM} and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(EAGAIN, INVALID_CONFIG)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EAGAIN}
 *          and @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *    4. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_current_partition_inc_lock_level()
 */
void LOCK_PREEMPTION (LOCK_LEVEL_TYPE *LOCK_LEVEL,
                      RETURN_CODE_TYPE *RETURN_CODE)
{
    // LOCK_LEVEL_TYPE may be wider than int32_t (e.g. on arm64).
    int32_t lock_level = (int32_t)*LOCK_LEVEL;
    int32_t ret = pok_partition_inc_lock_level(&lock_level);
    *LOCK_LEVEL = lock_level;
    if (ret == EOK) {
        arinc_preemption_lock_holder = kshd.current_thread_id;
    }
    switch (ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EPERM, NO_ACTION);
        MAP_ERROR(EAGAIN, INVALID_CONFIG); // yes, it's an error here...
        MAP_ERROR_DEFAULT(INVALID_PARAM); // shouldn't happen
    }
}

/**
 * @funcname UNLOCK_PREEMPTION
 *
 * @description
 * Decreases the preemption lock level of the partition (ARINC 653 service); at
 * 0 no process holds the lock.
 *
 * @params
 * @table
 * @row{LOCK_LEVEL, LOCK_LEVEL_TYPE *, [in,out] Where the new lock level is
 *   stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_preemption_lock_holder, pok_thread_id_t, The process that holds
 *   the preemption lock, or JET_THREAD_ID_NONE}
 * @endtable
 *
 * @locals
 * @table
 * @row{lock_level, int32_t, The lock level}
 * @row{ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p lock_level to @p{(int32_t)*LOCK_LEVEL}.
 * 2. Call @p pok_current_partition_dec_lock_level() with the address of
 *    @p lock_level, and store the result in @p ret.
 * 3. Set @p{*LOCK_LEVEL} to @p lock_level.
 * 4. If @p ret is equal to @p{EOK} and @p lock_level is equal to @p 0:
 *    1. Set @p arinc_preemption_lock_holder to @p{JET_THREAD_ID_NONE}.
 * 5. Depending on @p{ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EPERM, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EPERM} and
 *          @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_current_partition_dec_lock_level()
 */
void UNLOCK_PREEMPTION (LOCK_LEVEL_TYPE *LOCK_LEVEL,
                        RETURN_CODE_TYPE *RETURN_CODE)
{
    // LOCK_LEVEL_TYPE may be wider than int32_t (e.g. on arm64).
    int32_t lock_level = (int32_t)*LOCK_LEVEL;
    int32_t ret = pok_partition_dec_lock_level(&lock_level);
    *LOCK_LEVEL = lock_level;
    if ((ret == EOK) && (lock_level == 0)) {
        arinc_preemption_lock_holder = JET_THREAD_ID_NONE;
    }
    switch (ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EPERM, NO_ACTION);
        MAP_ERROR_DEFAULT(INVALID_PARAM); // shouldn't happen
    }
}

/*
 * Multicore services (ARINC 653P1-4).
 *
 * JetOS runs every partition on a single processor core, with
 * partition-relative core ID 0. All processes run on that core, so a core
 * affinity can't change anything and isn't stored.
 */

/**
 * @funcname INITIALIZE_PROCESS_CORE_AFFINITY
 *
 * @description
 * Sets the core affinity of a created process (ARINC 653P1-4 multicore
 * service), not in NORMAL mode. JetOS runs every partition on a single
 * processor core, with partition-relative core ID 0: all processes run on it,
 * so the affinity can't change anything and isn't stored.
 *
 * @params
 * @table
 * @row{PROCESS_ID, PROCESS_ID_TYPE, [in] The process.}
 * @row{PROCESSOR_CORE_ID, PROCESSOR_CORE_ID_TYPE, [in] The core: 0 or
 *   CORE_AFFINITY_NO_PREFERENCE.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, INVALID_CONFIG or INVALID_MODE.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{entry, void *, Its entry (not used)}
 * @row{name, char[30], The thread's name (not used)}
 * @row{status, pok_thread_status_t, Its status (not used)}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p PROCESS_ID is less than @p 1 or @p PROCESS_ID is greater than
 *    @p{(PROCESS_ID_TYPE)kshd.max_n_threads} or
 *    @p{pok_thread_get_status(PROCESS_ID - 1, name, &entry, &status)} is not
 *    equal to @p{EOK}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. If @p PROCESSOR_CORE_ID is not equal to @p{CORE_AFFINITY_NO_PREFERENCE}
 *    and @p PROCESSOR_CORE_ID is not equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 3. If @p kshd.partition_mode is equal to @p{POK_PARTITION_MODE_NORMAL}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *    2. Return.
 * 4. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - pok_thread_get_status()
 */
void INITIALIZE_PROCESS_CORE_AFFINITY (
    PROCESS_ID_TYPE        PROCESS_ID,
    PROCESSOR_CORE_ID_TYPE PROCESSOR_CORE_ID,
    RETURN_CODE_TYPE       *RETURN_CODE)
{
    char name[MAX_NAME_LENGTH];
    void *entry;
    pok_thread_status_t status;

    // Check the range before narrowing to the kernel's 8-bit thread ID.
    // The kernel rejects the main process, the error handler and
    // processes that aren't created yet.
    if ((PROCESS_ID < 1) || (PROCESS_ID > (PROCESS_ID_TYPE)kshd.max_n_threads)
        || (pok_thread_get_status(PROCESS_ID - 1, name, &entry, &status)
           != EOK)) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

    if ((PROCESSOR_CORE_ID != CORE_AFFINITY_NO_PREFERENCE)
        && (PROCESSOR_CORE_ID != 0)) {
        *RETURN_CODE = INVALID_CONFIG;
        return;
    }

    if (kshd.partition_mode == POK_PARTITION_MODE_NORMAL) {
        *RETURN_CODE = INVALID_MODE;
        return;
    }

    *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname GET_MY_PROCESSOR_CORE_ID
 *
 * @description
 * Returns the processor core of the current process (ARINC 653P1-4 multicore
 * service): always 0.
 *
 * @params
 * @table
 * @row{PROCESSOR_CORE_ID, PROCESSOR_CORE_ID_TYPE *, [out] Where the core ID is
 *   stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR.}
 * @endtable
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
 * 1. Set @p{*PROCESSOR_CORE_ID} to @p 0.
 * 2. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * None.
 */
void GET_MY_PROCESSOR_CORE_ID (
    PROCESSOR_CORE_ID_TYPE *PROCESSOR_CORE_ID,
    RETURN_CODE_TYPE       *RETURN_CODE)
{
    *PROCESSOR_CORE_ID = 0;
    *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname GET_MY_INDEX
 *
 * @description
 * Returns the index of the current process (ARINC 653P1-4): its position in
 * creation order, 1 for the first process created by CREATE_PROCESS, up to the
 * number of processes in the configuration. Unlike PROCESS_ID_TYPE, it can be
 * used directly as an array index (minus one); the main process and the error
 * handler have none.
 *
 * @params
 * @table
 * @row{PROCESS_INDEX, PROCESS_INDEX_TYPE *, [out] Where the index is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_MODE.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{current, pok_thread_id_t, The current thread}
 * @row{index, PROCESS_INDEX_TYPE, The index}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p current to @p kshd.current_thread_id.
 * 2. If @p kshd.partition_mode is not equal to @p{POK_PARTITION_MODE_NORMAL} or
 *    @p current is equal to @p{kshd.error_thread_id}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *    2. Return.
 * 3. Set @p index to @p current.
 * 4. If @p kshd.error_thread_id is not equal to @p{JET_THREAD_ID_NONE} and
 *    @p kshd.error_thread_id is less than @p{current}:
 *    1. Decrement @p index.
 * 5. Set @p{*PROCESS_INDEX} to @p index.
 * 6. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * None.
 */
void GET_MY_INDEX (
    PROCESS_INDEX_TYPE *PROCESS_INDEX,
    RETURN_CODE_TYPE   *RETURN_CODE)
{
    pok_thread_id_t current = kshd.current_thread_id;
    PROCESS_INDEX_TYPE index;

    // Like GET_MY_ID: the main process (runs only during initialization)
    // and the error handler have no index.
    if ((kshd.partition_mode != POK_PARTITION_MODE_NORMAL)
        || (current == kshd.error_thread_id)) {
        *RETURN_CODE = INVALID_MODE;
        return;
    }

    // Kernel thread 0 is the main process; the error handler, if created
    // before this process, takes one more thread slot.
    index = current;
    if ((kshd.error_thread_id != JET_THREAD_ID_NONE)
        && (kshd.error_thread_id < current)) {
        index--;
    }

    *PROCESS_INDEX = index;
    *RETURN_CODE = NO_ERROR;
}

#endif
