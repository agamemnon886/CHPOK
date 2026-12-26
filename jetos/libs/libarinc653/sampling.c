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
 * Modified by Kirill Brazhnikov, 2026-10-31: message length is passed
 * with the type the kernel expects (64-bit support).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: CREATE_SAMPLING_PORT accepts
 * any positive refresh period, rejects MAX_MESSAGE_SIZE values above
 * SYSTEM_LIMIT_MESSAGE_SIZE (they were truncated before the kernel
 * compared them) and sets SAMPLING_PORT_ID only on success.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: name
 * parameters and the message parameter of the send or write service are
 * const (they are only read), so callers can pass string literals and
 * const data.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros MAP_ERROR() and
 * MAP_ERROR_DEFAULT() are moved to libpok/include/arinc653/arincutils.h.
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
 * int32_t instead of pok_ret_e. WRITE_SAMPLING_MESSAGE on a destination port
 * returns INVALID_MODE, as ARINC 653 requires, no longer INVALID_CONFIG.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: READ_SAMPLING_MESSAGE returns
 * INVALID_PARAM instead of INVALID_CONFIG for a port that does not exist, and
 * stores the validity INVALID if there is no message; GET_SAMPLING_PORT_ID
 * stores an identifier only if the port exists;
 * SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA refuses the identifiers of 0 or less
 * itself.
 */

/**
 * @file
 * ARINC 653 sampling ports (inter-partition communication):
 * CREATE_SAMPLING_PORT, WRITE_SAMPLING_MESSAGE, READ_SAMPLING_MESSAGE,
 * GET_SAMPLING_PORT_ID, GET_SAMPLING_PORT_STATUS, and a check for new
 * data.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_SAMPLING

#include <types.h>
#include <middleware/port.h>
#include <arinc653/types.h>
#include <arinc653/sampling.h>
#include <arinc653/partition.h>
#include <core/thread.h>
#include <utils.h>
#include <arinc653/arincutils.h>

/**
 * @funcname CREATE_SAMPLING_PORT
 *
 * @description
 * Creates a sampling port of the configuration (ARINC 653 service).
 * MAX_MESSAGE_SIZE is wider than the kernel's pok_port_size_t on 64-bit
 * targets, so its range is checked here: a truncated value could match the
 * configured size. Negative refresh periods (INFINITE_TIME_VALUE too) are out
 * of range; the kernel also rejects 0.
 *
 * @params
 * @table
 * @row{SAMPLING_PORT_NAME, const SAMPLING_PORT_NAME_TYPE, [in] The name.}
 * @row{MAX_MESSAGE_SIZE, MESSAGE_SIZE_TYPE, [in] The maximum size of a
 *   message.}
 * @row{PORT_DIRECTION, PORT_DIRECTION_TYPE, [in] SOURCE or DESTINATION.}
 * @row{REFRESH_PERIOD, SYSTEM_TIME_TYPE, [in] The refresh period.}
 * @row{SAMPLING_PORT_ID, SAMPLING_PORT_ID_TYPE *, [out] Where its ID is stored
 *   (the kernel's ID plus 1).}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_CONFIG, NO_ACTION (it exists) or INVALID_MODE.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_direction, pok_port_direction_t, The kernel's direction}
 * @row{core_id, pok_port_id_t, The kernel's port ID}
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p MAX_MESSAGE_SIZE is less than or equal to @p 0 or
 *    @p MAX_MESSAGE_SIZE is greater than @p{SYSTEM_LIMIT_MESSAGE_SIZE} or
 *    @p REFRESH_PERIOD is less than @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 2. Depending on @p{PORT_DIRECTION}:
 *    1. Case @p{SOURCE}:
 *       1. Set @p core_direction to @p{POK_PORT_DIRECTION_OUT}.
 *       2. Leave the switch.
 *    2. Case @p{DESTINATION}:
 *       1. Set @p core_direction to @p{POK_PORT_DIRECTION_IN}.
 *       2. Leave the switch.
 *    3. Otherwise (default):
 *       1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *       2. Return.
 * 3. Call @p pok_port_sampling_create() with the arguments
 *    @p SAMPLING_PORT_NAME, @p MAX_MESSAGE_SIZE, @p core_direction, the address
 *    of @p REFRESH_PERIOD and the address of @p core_id, and store the result
 *    in @p core_ret.
 * 4. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{*SAMPLING_PORT_ID} to @p{(SAMPLING_PORT_ID_TYPE) core_id + 1}.
 * 5. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EINVAL, INVALID_CONFIG)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EINVAL}
 *          and @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(ENOENT, INVALID_CONFIG)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ENOENT} and @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(EEXIST, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EEXIST}
 *          and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    5. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EPERM}
 *          and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    6. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_sampling_create()
 */
void CREATE_SAMPLING_PORT (
	 /*in */ const SAMPLING_PORT_NAME_TYPE    SAMPLING_PORT_NAME,
			 /*in */ MESSAGE_SIZE_TYPE          MAX_MESSAGE_SIZE,
			 /*in */ PORT_DIRECTION_TYPE        PORT_DIRECTION,
			 /*in */ SYSTEM_TIME_TYPE           REFRESH_PERIOD,
			 /*out*/ SAMPLING_PORT_ID_TYPE      *SAMPLING_PORT_ID,
			 /*out*/ RETURN_CODE_TYPE           *RETURN_CODE )
{
	 pok_port_direction_t core_direction;
	 pok_port_id_t        core_id;
	 int32_t            core_ret;

	 /*
	  * MAX_MESSAGE_SIZE is wider than the kernel's pok_port_size_t on 64-bit
	  * targets, so check its range here: a truncated value could match the
	  * configured size. INFINITE_TIME_VALUE (-1) and other negative
	  * refresh periods are out of range; the kernel also rejects 0.
	  */
	 if ((MAX_MESSAGE_SIZE <= 0)
             || (MAX_MESSAGE_SIZE > SYSTEM_LIMIT_MESSAGE_SIZE)
		 || (REFRESH_PERIOD < 0))
		 {
			 *RETURN_CODE = INVALID_CONFIG;
			 return ;
		 }

	 switch (PORT_DIRECTION)
	 {
			case SOURCE:
				 core_direction = POK_PORT_DIRECTION_OUT;
				 break;

			case DESTINATION:
				 core_direction = POK_PORT_DIRECTION_IN;
				 break;

			default:
				 *RETURN_CODE = INVALID_CONFIG;
				 return;
	 }

     // SYSTEM_TIME_TYPE and pok_time_t are both int64_t.
     core_ret = pok_port_sampling_create (SAMPLING_PORT_NAME, MAX_MESSAGE_SIZE, core_direction, &REFRESH_PERIOD, &core_id);

	 if (core_ret == EOK) {
		 *SAMPLING_PORT_ID = (SAMPLING_PORT_ID_TYPE) core_id + 1;
	 }

   switch (core_ret) {
      MAP_ERROR(EOK, NO_ERROR);
      // For this function any error in parameter is treated as INVALID_CONFIG
      MAP_ERROR(EINVAL, INVALID_CONFIG);
      // No sampling port with this name is configured for the partition.
      MAP_ERROR(ENOENT, INVALID_CONFIG);
      MAP_ERROR(EEXIST, NO_ACTION);
      MAP_ERROR(EPERM, INVALID_MODE);
      MAP_ERROR_DEFAULT(INVALID_CONFIG); // random error status, should never happen
   }
}

/**
 * @funcname WRITE_SAMPLING_MESSAGE
 *
 * @description
 * Writes a message to a source sampling port (ARINC 653 service).
 *
 * @params
 * @table
 * @row{SAMPLING_PORT_ID, SAMPLING_PORT_ID_TYPE, [in] The port.}
 * @row{MESSAGE_ADDR, const APEX_BYTE *, [in] The message.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE, [in] Its length.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, INVALID_CONFIG (bad length) or INVALID_MODE.}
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
 * 1. If @p LENGTH is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. If @p SAMPLING_PORT_ID is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 3. Call @p pok_port_sampling_write() with the arguments
 *    @p{SAMPLING_PORT_ID - 1}, @p MESSAGE_ADDR and @p LENGTH, and store the
 *    result in @p core_ret.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EBADF, INVALID_PARAM)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EBADF}
 *          and @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(EINVAL, INVALID_CONFIG)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EINVAL}
 *          and @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ENOTSUP} and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_sampling_write()
 */
void WRITE_SAMPLING_MESSAGE (
			 /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID,
	 /*in */ const APEX_BYTE *         MESSAGE_ADDR,     /* by reference */
			 /*in */ MESSAGE_SIZE_TYPE          LENGTH,
			 /*out*/ RETURN_CODE_TYPE           *RETURN_CODE )
{
    int32_t core_ret;

    if (LENGTH <= 0) {
        *RETURN_CODE = INVALID_PARAM;
	return;
    }
    if (SAMPLING_PORT_ID <= 0) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }
    core_ret = pok_port_sampling_write (SAMPLING_PORT_ID - 1, MESSAGE_ADDR, LENGTH);
    switch (core_ret) {
      MAP_ERROR(EOK, NO_ERROR);
      MAP_ERROR(EBADF, INVALID_PARAM); // port doesn't exists
      MAP_ERROR(EINVAL, INVALID_CONFIG); // incorrect length
      MAP_ERROR(ENOTSUP, INVALID_MODE);
      MAP_ERROR_DEFAULT(INVALID_CONFIG); // random error status, should never happen
    }
}

/**
 * @funcname READ_SAMPLING_MESSAGE
 *
 * @description
 * Reads the message of a destination sampling port (ARINC 653 service), with
 * its validity (whether it is within the refresh period).
 *
 * @params
 * @table
 * @row{SAMPLING_PORT_ID, SAMPLING_PORT_ID_TYPE, [in] The port.}
 * @row{MESSAGE_ADDR, MESSAGE_ADDR_TYPE, [out] Where the message is stored.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE *, [in,out] Where its length is stored.}
 * @row{VALIDITY, VALIDITY_TYPE *, [out] Where its validity is stored (INVALID
 *   if there is no message).}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION (no message), INVALID_PARAM, INVALID_MODE or
 *   INVALID_CONFIG.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @row{core_validity, pok_bool_t, The kernel's validity}
 * @row{length, pok_port_size_t, The length, as the kernel's type}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p SAMPLING_PORT_ID is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p length to @p{(pok_port_size_t)*LENGTH}.
 * 3. Call @p pok_port_sampling_read() with the arguments
 *    @p{SAMPLING_PORT_ID - 1}, @p MESSAGE_ADDR, the address of @p length and
 *    the address of @p core_validity, and store the result in @p core_ret.
 * 4. Set @p{*LENGTH} to @p length.
 * 5. If @p core_ret is equal to @p{EOK} or @p core_ret is equal to @p{ENOMSG}:
 *    1. If @p core_validity is true:
 *       1. Set @p{*VALIDITY} to @p{VALID}.
 *    2. Otherwise:
 *       1. Set @p{*VALIDITY} to @p{INVALID}.
 * 6. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(ENOMSG, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{ENOMSG}
 *          and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(EBADF, INVALID_PARAM)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EBADF} and
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ENOTSUP} and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_sampling_read()
 */
void READ_SAMPLING_MESSAGE (
			 /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID,
			 /*out*/ MESSAGE_ADDR_TYPE          MESSAGE_ADDR,
			 /*out*/ MESSAGE_SIZE_TYPE          *LENGTH,
			 /*out*/ VALIDITY_TYPE              *VALIDITY,
			 /*out*/ RETURN_CODE_TYPE           *RETURN_CODE )
{
    int32_t core_ret;
    pok_bool_t core_validity;

    if (SAMPLING_PORT_ID <= 0) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

    // MESSAGE_SIZE_TYPE may be wider than pok_port_size_t (e.g. on arm64).
    pok_port_size_t length = (pok_port_size_t)*LENGTH;
    core_ret = pok_port_sampling_read (SAMPLING_PORT_ID - 1, MESSAGE_ADDR, &length, &core_validity);
    *LENGTH = length;

    // The kernel gives the validity FALSE if there is no message.
    if ((core_ret == EOK) || (core_ret == ENOMSG)) {
        if (core_validity) {
            *VALIDITY = VALID;
        } else {
            *VALIDITY = INVALID;
        }
    }

    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(ENOMSG, NO_ACTION);
        MAP_ERROR(EBADF, INVALID_PARAM); // the port doesn't exist
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR_DEFAULT(INVALID_CONFIG); // random error status, should never happen
    }
}

/**
 * @funcname GET_SAMPLING_PORT_ID
 *
 * @description
 * Returns the ID of a sampling port by name (ARINC 653 service).
 *
 * @params
 * @table
 * @row{SAMPLING_PORT_NAME, const SAMPLING_PORT_NAME_TYPE, [in] The name.}
 * @row{SAMPLING_PORT_ID, SAMPLING_PORT_ID_TYPE *, [out] Where the ID is
 *   stored.}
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
 * @row{id, pok_port_id_t, The kernel's port ID}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p pok_port_sampling_id() with the arguments @p SAMPLING_PORT_NAME
 *    and the address of @p id, and store the result in @p core_ret.
 * 2. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{*SAMPLING_PORT_ID} to @p{(SAMPLING_PORT_ID_TYPE) id + 1}.
 * 3. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_sampling_id()
 */
void GET_SAMPLING_PORT_ID (
	 /*in */ const SAMPLING_PORT_NAME_TYPE    SAMPLING_PORT_NAME,
			 /*out*/ SAMPLING_PORT_ID_TYPE      *SAMPLING_PORT_ID,
			 /*out*/ RETURN_CODE_TYPE           *RETURN_CODE )
{
    int32_t core_ret;
    pok_port_id_t id;

    core_ret = pok_port_sampling_id(SAMPLING_PORT_NAME, &id);
    if (core_ret == EOK) {
        *SAMPLING_PORT_ID = (SAMPLING_PORT_ID_TYPE) id + 1;
    }
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR_DEFAULT(INVALID_CONFIG);
    }
}

/**
 * @funcname GET_SAMPLING_PORT_STATUS
 *
 * @description
 * Returns the status of a sampling port (ARINC 653 service): the refresh
 * period, maximum message size, direction and validity of the last message.
 *
 * @params
 * @table
 * @row{SAMPLING_PORT_ID, SAMPLING_PORT_ID_TYPE, [in] The port.}
 * @row{SAMPLING_PORT_STATUS, SAMPLING_PORT_STATUS_TYPE *, [out] Where the
 *   status is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @row{status, pok_port_sampling_status_t, The kernel's status}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p SAMPLING_PORT_ID is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Call @p pok_port_sampling_status() with the arguments
 *    @p{SAMPLING_PORT_ID - 1} and the address of @p status, and store the
 *    result in @p core_ret.
 * 3. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{SAMPLING_PORT_STATUS->REFRESH_PERIOD} to @p status.refresh.
 *    2. Set @p{SAMPLING_PORT_STATUS->MAX_MESSAGE_SIZE} to @p status.size.
 *    3. If @p status.direction is equal to @p{POK_PORT_DIRECTION_OUT}:
 *       1. Set @p{SAMPLING_PORT_STATUS->PORT_DIRECTION} to @p{SOURCE}.
 *    4. Otherwise:
 *       1. Set @p{SAMPLING_PORT_STATUS->PORT_DIRECTION} to @p{DESTINATION}.
 *    5. If @p status.validity is true:
 *       1. Set @p{SAMPLING_PORT_STATUS->LAST_MSG_VALIDITY} to @p{VALID}.
 *    6. Otherwise:
 *       1. Set @p{SAMPLING_PORT_STATUS->LAST_MSG_VALIDITY} to @p{INVALID}.
 * 4. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_sampling_status()
 */
void GET_SAMPLING_PORT_STATUS (
			 /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID,
			 /*out*/ SAMPLING_PORT_STATUS_TYPE  *SAMPLING_PORT_STATUS,
			 /*out*/ RETURN_CODE_TYPE           *RETURN_CODE )
{
    int32_t core_ret;
    pok_port_sampling_status_t status;

    if (SAMPLING_PORT_ID <= 0) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

    core_ret = pok_port_sampling_status(SAMPLING_PORT_ID - 1, &status);

    if (core_ret == EOK) {
        SAMPLING_PORT_STATUS->REFRESH_PERIOD = status.refresh;
        SAMPLING_PORT_STATUS->MAX_MESSAGE_SIZE = status.size;
        if (status.direction == POK_PORT_DIRECTION_OUT) {
            SAMPLING_PORT_STATUS->PORT_DIRECTION = SOURCE;
        } else {
            SAMPLING_PORT_STATUS->PORT_DIRECTION = DESTINATION;
        }
        if (status.validity) {
            SAMPLING_PORT_STATUS->LAST_MSG_VALIDITY = VALID;
        } else {
            SAMPLING_PORT_STATUS->LAST_MSG_VALIDITY = INVALID;
        }
    }

    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR_DEFAULT(INVALID_PARAM);
    }
}

/**
 * @funcname SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA
 *
 * @description
 * Tells whether a destination sampling port has a message that hasn't been read
 * yet (JetOS extension).
 *
 * @params
 * @table
 * @row{SAMPLING_PORT_ID, SAMPLING_PORT_ID_TYPE, [in] The port.}
 * @endtable
 *
 * @return The kernel's result converted to pok_bool_t: FALSE (EOK) if
 *         there is new data, TRUE if there is none or on an error.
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
 * 1. If @p SAMPLING_PORT_ID is less than or equal to @p 0:
 *    1. Return @p{TRUE}.
 * 2. Call @p pok_port_sampling_check() with the argument
 *    @p{SAMPLING_PORT_ID - 1}, and return its result.
 *
 * @calls
 * - pok_port_sampling_check()
 */
pok_bool_t SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA(
        /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID)
{
    if (SAMPLING_PORT_ID <= 0) {
        return TRUE;
    }

    return pok_port_sampling_check(SAMPLING_PORT_ID - 1);
}

#endif
