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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the kernel
 * port ID is converted to the APEX type before the addition.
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
 * pok_queuing_discipline_e (was pok_queuing_discipline_t), pok_ret_e (was
 * pok_ret_t).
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
 * int32_t instead of pok_ret_e. The case of POK_ERRNO_PARAM in
 * SEND_QUEUING_MESSAGE, which the kernel never returned, is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: SEND_QUEUING_MESSAGE and
 * RECEIVE_QUEUING_MESSAGE return INVALID_PARAM instead of INVALID_CONFIG for a
 * port that does not exist, and SEND_QUEUING_MESSAGE for a length of 0 or less;
 * CREATE_QUEUING_PORT stores an identifier only if it has created the port;
 * CLEAR_QUEUING_PORT refuses the identifiers of 0 or less itself.
 */

/**
 * @file
 * ARINC 653 queuing ports (inter-partition communication):
 * CREATE_QUEUING_PORT, SEND_QUEUING_MESSAGE, RECEIVE_QUEUING_MESSAGE,
 * GET_QUEUING_PORT_ID, GET_QUEUING_PORT_STATUS and CLEAR_QUEUING_PORT.
 */

#include <config.h>

#include <core/dependencies.h>

#ifdef POK_NEEDS_ARINC653_QUEUEING

#include <types.h>
#include <middleware/port.h>
#include <arinc653/types.h>
#include <arinc653/queueing.h>
#include <utils.h>
#include <arinc653/arincutils.h>

/**
 * @funcname CREATE_QUEUING_PORT
 *
 * @description
 * Creates a queuing port of the configuration (ARINC 653 service).
 *
 * @params
 * @table
 * @row{QUEUING_PORT_NAME, const QUEUING_PORT_NAME_TYPE, [in] The name.}
 * @row{MAX_MESSAGE_SIZE, MESSAGE_SIZE_TYPE, [in] The maximum size of a
 *   message.}
 * @row{MAX_NB_MESSAGE, MESSAGE_RANGE_TYPE, [in] The maximum number of
 *   messages.}
 * @row{PORT_DIRECTION, PORT_DIRECTION_TYPE, [in] SOURCE or DESTINATION.}
 * @row{QUEUING_DISCIPLINE, QUEUING_DISCIPLINE_TYPE, [in] The discipline of the
 *   waiting processes (FIFO or PRIORITY).}
 * @row{QUEUING_PORT_ID, QUEUING_PORT_ID_TYPE *, [out] Where its ID is stored
 *   (the kernel's ID plus 1), if the port is created.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION (it exists), INVALID_MODE or INVALID_CONFIG.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_direction, pok_port_direction_t, The kernel's direction}
 * @row{core_discipline, pok_queuing_discipline_e, The kernel's discipline}
 * @row{core_id, pok_port_id_t, The kernel's port ID}
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Depending on @p{QUEUING_DISCIPLINE}:
 *    1. Case @p{PRIORITY}:
 *       1. Set @p core_discipline to @p{POK_QUEUING_DISCIPLINE_PRIORITY}.
 *       2. Leave the switch.
 *    2. Case @p{FIFO}:
 *       1. Set @p core_discipline to @p{POK_QUEUING_DISCIPLINE_FIFO}.
 *       2. Leave the switch.
 *    3. Otherwise (default):
 *       1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *       2. Return.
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
 * 3. Call @p pok_port_queuing_create() with the arguments @p QUEUING_PORT_NAME,
 *    @p MAX_MESSAGE_SIZE, @p MAX_NB_MESSAGE, @p core_direction,
 *    @p core_discipline and the address of @p core_id, and store the result in
 *    @p core_ret.
 * 4. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{*QUEUING_PORT_ID} to @p{(QUEUING_PORT_ID_TYPE) core_id + 1}.
 * 5. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EEXIST, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EEXIST}
 *          and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EPERM}
 *          and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_queuing_create()
 */
void CREATE_QUEUING_PORT (
      /*in */ const QUEUING_PORT_NAME_TYPE    QUEUING_PORT_NAME,
      /*in */ MESSAGE_SIZE_TYPE         MAX_MESSAGE_SIZE,
      /*in */ MESSAGE_RANGE_TYPE        MAX_NB_MESSAGE,
      /*in */ PORT_DIRECTION_TYPE       PORT_DIRECTION,
      /*in */ QUEUING_DISCIPLINE_TYPE   QUEUING_DISCIPLINE,
      /*out*/ QUEUING_PORT_ID_TYPE      *QUEUING_PORT_ID,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE)
{
   int32_t                        core_ret;
   pok_port_id_t                    core_id;
   pok_queuing_discipline_e         core_discipline;
   pok_port_direction_t             core_direction;

   switch (QUEUING_DISCIPLINE)
   {
     case PRIORITY:
         core_discipline = POK_QUEUING_DISCIPLINE_PRIORITY;
         break;

     case FIFO:
         core_discipline = POK_QUEUING_DISCIPLINE_FIFO;
         break;

      default:
         *RETURN_CODE = INVALID_CONFIG;
         return;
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

   core_ret = pok_port_queuing_create(QUEUING_PORT_NAME,
      MAX_MESSAGE_SIZE, MAX_NB_MESSAGE, core_direction, core_discipline,
      &core_id);

   if (core_ret == EOK) {
      *QUEUING_PORT_ID = (QUEUING_PORT_ID_TYPE) core_id + 1;
   }

   switch (core_ret) {
      MAP_ERROR(EOK, NO_ERROR);
      MAP_ERROR(EEXIST, NO_ACTION);
      MAP_ERROR(EPERM, INVALID_MODE);
      MAP_ERROR_DEFAULT(INVALID_CONFIG);
   }
}

/**
 * @funcname SEND_QUEUING_MESSAGE
 *
 * @description
 * Sends a message to a queuing port (ARINC 653 service), waiting up to a
 * time-out if it is full.
 *
 * @params
 * @table
 * @row{QUEUING_PORT_ID, QUEUING_PORT_ID_TYPE, [in] The port.}
 * @row{MESSAGE_ADDR, const APEX_BYTE *, [in] The message.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE, [in] Its length.}
 * @row{TIME_OUT, SYSTEM_TIME_TYPE, [in] The time-out (0: no wait).}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM (no such port, or a length of 0 or less),
 *   INVALID_MODE, NOT_AVAILABLE, TIMED_OUT or INVALID_CONFIG (the message is
 *   too long).}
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
 * 1. If @p QUEUING_PORT_ID is less than or equal to @p 0 or @p LENGTH is less
 *    than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Call @p pok_port_queuing_send() with the arguments
 *    @p{QUEUING_PORT_ID - 1}, @p MESSAGE_ADDR, @p LENGTH and the address of
 *    @p TIME_OUT, and store the result in @p core_ret.
 * 3. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EBADF, INVALID_PARAM)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EBADF} and
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ENOTSUP} and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(EDEADLK, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EDEADLK} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    5. Case @p{MAP_ERROR(EAGAIN, NOT_AVAILABLE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EAGAIN}
 *          and @p{NOT_AVAILABLE}.
 *       2. Leave the switch.
 *    6. Case @p{MAP_ERROR(ETIMEDOUT, TIMED_OUT)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ETIMEDOUT} and @p{TIMED_OUT}.
 *       2. Leave the switch.
 *    7. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_queuing_send()
 */
void SEND_QUEUING_MESSAGE (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*in */ const APEX_BYTE *        MESSAGE_ADDR,       /* by reference */
      /*in */ MESSAGE_SIZE_TYPE         LENGTH,
      /*in */ SYSTEM_TIME_TYPE          TIME_OUT,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE)
{
    int32_t core_ret;

    if ((QUEUING_PORT_ID <= 0) || (LENGTH <= 0)) {
        *RETURN_CODE = INVALID_PARAM;
        return;
    }

    core_ret = pok_port_queuing_send (QUEUING_PORT_ID - 1, MESSAGE_ADDR, LENGTH, &TIME_OUT);

    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EBADF, INVALID_PARAM);
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR(EDEADLK, INVALID_MODE);
        MAP_ERROR(EAGAIN, NOT_AVAILABLE);
        MAP_ERROR(ETIMEDOUT, TIMED_OUT); 
        MAP_ERROR_DEFAULT(INVALID_CONFIG);
    }
}

/**
 * @funcname RECEIVE_QUEUING_MESSAGE
 *
 * @description
 * Receives a message from a queuing port (ARINC 653 service), waiting up to a
 * time-out if it is empty.
 *
 * @params
 * @table
 * @row{QUEUING_PORT_ID, QUEUING_PORT_ID_TYPE, [in] The port.}
 * @row{TIME_OUT, SYSTEM_TIME_TYPE, [in] The time-out (0: no wait).}
 * @row{MESSAGE_ADDR, MESSAGE_ADDR_TYPE, [out] Where the message is stored.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE *, [in,out] Where its length is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, INVALID_MODE, NOT_AVAILABLE, TIMED_OUT or
 *   INVALID_CONFIG (overflow).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @row{length, pok_port_size_t, The length, as the kernel's type}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p QUEUING_PORT_ID is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p length to @p{(pok_port_size_t)*LENGTH}.
 * 3. Call @p pok_port_queuing_receive() with the arguments
 *    @p{QUEUING_PORT_ID - 1}, the address of @p TIME_OUT, @p MESSAGE_ADDR and
 *    the address of @p length, and store the result in @p core_ret.
 * 4. Set @p{*LENGTH} to @p length.
 * 5. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EBADF, INVALID_PARAM)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EBADF} and
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ENOTSUP} and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_ERROR(EDEADLK, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EDEADLK} and
 *          @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    5. Case @p{MAP_ERROR(ENOMSG, NOT_AVAILABLE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{ENOMSG}
 *          and @p{NOT_AVAILABLE}.
 *       2. Leave the switch.
 *    6. Case @p{MAP_ERROR(ETIMEDOUT, TIMED_OUT)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{ETIMEDOUT} and @p{TIMED_OUT}.
 *       2. Leave the switch.
 *    7. Case @p{MAP_ERROR(EOVERFLOW, INVALID_CONFIG)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EOVERFLOW} and @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *    8. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_queuing_receive()
 */
void RECEIVE_QUEUING_MESSAGE (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*in */ SYSTEM_TIME_TYPE          TIME_OUT,
      /*out*/ MESSAGE_ADDR_TYPE         MESSAGE_ADDR,
      /*out*/ MESSAGE_SIZE_TYPE         *LENGTH,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE )
{
   int32_t core_ret;

   if (QUEUING_PORT_ID <= 0) {
       *RETURN_CODE = INVALID_PARAM;
       return;
   }
   
   // MESSAGE_SIZE_TYPE may be wider than pok_port_size_t (e.g. on arm64).
   pok_port_size_t length = (pok_port_size_t)*LENGTH;
   core_ret = pok_port_queuing_receive (QUEUING_PORT_ID - 1, &TIME_OUT, MESSAGE_ADDR, &length);
   *LENGTH = length;

   switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EBADF, INVALID_PARAM);
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR(EDEADLK, INVALID_MODE);
        MAP_ERROR(ENOMSG, NOT_AVAILABLE);
        MAP_ERROR(ETIMEDOUT, TIMED_OUT);
        MAP_ERROR(EOVERFLOW, INVALID_CONFIG);
        MAP_ERROR_DEFAULT(INVALID_CONFIG);
    }
}

/**
 * @funcname GET_QUEUING_PORT_ID
 *
 * @description
 * Returns the ID of a queuing port by name (ARINC 653 service).
 *
 * @params
 * @table
 * @row{QUEUING_PORT_NAME, const QUEUING_PORT_NAME_TYPE, [in] The name.}
 * @row{QUEUING_PORT_ID, QUEUING_PORT_ID_TYPE *, [out] Where the ID is stored.}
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
 * 1. Call @p pok_port_queuing_id() with the arguments @p QUEUING_PORT_NAME and
 *    the address of @p id, and store the result in @p core_ret.
 * 2. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{*QUEUING_PORT_ID} to @p{(QUEUING_PORT_ID_TYPE) id + 1}.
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
 * - pok_port_queuing_id()
 */
void GET_QUEUING_PORT_ID (
      /*in */ const QUEUING_PORT_NAME_TYPE    QUEUING_PORT_NAME,
      /*out*/ QUEUING_PORT_ID_TYPE      *QUEUING_PORT_ID,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE)
{
    int32_t core_ret;
    pok_port_id_t id;

    core_ret = pok_port_queuing_id(QUEUING_PORT_NAME, &id);

    if (core_ret == EOK) {
        *QUEUING_PORT_ID = (QUEUING_PORT_ID_TYPE) id + 1;
    }
   
    switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR_DEFAULT(INVALID_CONFIG);
    }
}

/**
 * @funcname GET_QUEUING_PORT_STATUS
 *
 * @description
 * Returns the status of a queuing port (ARINC 653 service): the number of
 * messages, the maximum number and size, the direction and the number of
 * waiting processes.
 *
 * @params
 * @table
 * @row{QUEUING_PORT_ID, QUEUING_PORT_ID_TYPE, [in] The port.}
 * @row{QUEUING_PORT_STATUS, QUEUING_PORT_STATUS_TYPE *, [out] Where the status
 *   is stored.}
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
 * @row{status, pok_port_queuing_status_t, The kernel's status}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p QUEUING_PORT_ID is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Call @p pok_port_queuing_status() with the arguments
 *    @p{QUEUING_PORT_ID - 1} and the address of @p status, and store the result
 *    in @p core_ret.
 * 3. If @p core_ret is equal to @p{EOK}:
 *    1. Set @p{QUEUING_PORT_STATUS->NB_MESSAGE} to @p status.nb_message.
 *    2. Set @p{QUEUING_PORT_STATUS->MAX_NB_MESSAGE} to
 *       @p status.max_nb_message.
 *    3. Set @p{QUEUING_PORT_STATUS->MAX_MESSAGE_SIZE} to
 *       @p status.max_message_size.
 *    4. Depending on @p{status.direction}:
 *       1. Case @p{POK_PORT_DIRECTION_OUT}:
 *          1. Set @p{QUEUING_PORT_STATUS->PORT_DIRECTION} to @p{SOURCE}.
 *          2. Leave the switch.
 *       2. Case @p{POK_PORT_DIRECTION_IN}:
 *          1. Set @p{QUEUING_PORT_STATUS->PORT_DIRECTION} to @p{DESTINATION}.
 *          2. Leave the switch.
 *       3. Otherwise (default):
 *          1. Leave the switch.
 *    5. Set @p{QUEUING_PORT_STATUS->WAITING_PROCESSES} to
 *       @p status.waiting_processes.
 *    6. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 * 4. Otherwise:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *
 * @calls
 * - pok_port_queuing_status()
 */
void GET_QUEUING_PORT_STATUS (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*out*/ QUEUING_PORT_STATUS_TYPE *QUEUING_PORT_STATUS,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE)
{
  int32_t core_ret;
  pok_port_queuing_status_t status;
  
    if (QUEUING_PORT_ID <= 0) {
       *RETURN_CODE = INVALID_PARAM;
       return;
    }

   core_ret = pok_port_queuing_status(QUEUING_PORT_ID - 1, &status);
   if (core_ret == EOK) {
       QUEUING_PORT_STATUS->NB_MESSAGE = status.nb_message;
       QUEUING_PORT_STATUS->MAX_NB_MESSAGE = status.max_nb_message;
       QUEUING_PORT_STATUS->MAX_MESSAGE_SIZE = status.max_message_size;
       switch (status.direction) {
         case POK_PORT_DIRECTION_OUT:
          QUEUING_PORT_STATUS->PORT_DIRECTION = SOURCE;
          break;
         case POK_PORT_DIRECTION_IN:
          QUEUING_PORT_STATUS->PORT_DIRECTION = DESTINATION;
          break;
         default:
          break; // XXX assert(0)
       }
       QUEUING_PORT_STATUS->WAITING_PROCESSES = status.waiting_processes;
       *RETURN_CODE = NO_ERROR;
   } else {
       *RETURN_CODE = INVALID_PARAM;
   }
}

/**
 * @funcname CLEAR_QUEUING_PORT
 *
 * @description
 * Removes the messages of a destination queuing port (ARINC 653 service).
 *
 * @params
 * @table
 * @row{QUEUING_PORT_ID, QUEUING_PORT_ID_TYPE, [in] The port.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, INVALID_MODE or INVALID_CONFIG.}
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
 * 1. If @p QUEUING_PORT_ID is less than or equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Call @p pok_port_queuing_clear() with the argument
 *    @p{QUEUING_PORT_ID - 1}, and store the result in @p core_ret.
 * 3. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EBADF, INVALID_PARAM)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EBADF}
 *          and @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(ENOTSUP, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{ENOTSUP}
 *          and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_CONFIG}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_port_queuing_clear()
 */
void CLEAR_QUEUING_PORT (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE)
{
   int32_t core_ret;

   if (QUEUING_PORT_ID <= 0) {
       *RETURN_CODE = INVALID_PARAM;
       return;
   }

   core_ret = pok_port_queuing_clear(QUEUING_PORT_ID - 1);

   switch (core_ret) {
        MAP_ERROR(EOK, NO_ERROR);
        MAP_ERROR(EBADF, INVALID_PARAM);
        MAP_ERROR(ENOTSUP, INVALID_MODE);
        MAP_ERROR_DEFAULT(INVALID_CONFIG);
    }
}

#endif
