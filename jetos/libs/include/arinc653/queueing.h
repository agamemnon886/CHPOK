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
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: name
 * parameters and the message parameter of the send or write service are
 * const (they are only read), so callers can pass string literals and
 * const data.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/include/arinc653/queueing.h; the comments name the files by their new
 * places.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_QUEUEING

#ifndef POK_NEEDS_ARINC653_PROCESS
/* Documented in jetos/libs/include/config.h. */
#define POK_NEEDS_ARINC653_PROCESS
#endif

#include <arinc653/process.h>
#include <arinc653/types.h>

#ifndef APEX_QUEUING
#define APEX_QUEUING

/**
 * @macroname MAX_NUMBER_OF_QUEUING_PORTS
 *
 * @description
 * The maximum number of queuing ports of a partition
 * (SYSTEM_LIMIT_NUMBER_OF_QUEUING_PORTS).
 */
#define   MAX_NUMBER_OF_QUEUING_PORTS     SYSTEM_LIMIT_NUMBER_OF_QUEUING_PORTS

/**
 * @typename QUEUING_PORT_NAME_TYPE
 *
 * @description
 * The name of a queuing port.
 */
typedef   NAME_TYPE        QUEUING_PORT_NAME_TYPE;

/**
 * @typename QUEUING_PORT_ID_TYPE
 *
 * @description
 * The identifier of a queuing port.
 */
typedef   APEX_INTEGER     QUEUING_PORT_ID_TYPE;

/**
 * @typename QUEUING_PORT_STATUS_TYPE
 *
 * @description
 * The status of a queuing port (GET_QUEUING_PORT_STATUS()).
 */
typedef struct {
   /**
    * The number of messages in the port.
    */
   MESSAGE_RANGE_TYPE       NB_MESSAGE;
   /**
    * The capacity of the port, in messages.
    */
   MESSAGE_RANGE_TYPE       MAX_NB_MESSAGE;
   /**
    * The maximum size of a message.
    */
   MESSAGE_SIZE_TYPE        MAX_MESSAGE_SIZE;
   /**
    * Whether the port sends or receives.
    */
   PORT_DIRECTION_TYPE      PORT_DIRECTION;
   /**
    * The number of processes waiting.
    */
   WAITING_RANGE_TYPE       WAITING_PROCESSES;
} QUEUING_PORT_STATUS_TYPE;

/** @prototypes */
extern void CREATE_QUEUING_PORT (
      /*in */ const QUEUING_PORT_NAME_TYPE    QUEUING_PORT_NAME,
      /*in */ MESSAGE_SIZE_TYPE         MAX_MESSAGE_SIZE,
      /*in */ MESSAGE_RANGE_TYPE        MAX_NB_MESSAGE,
      /*in */ PORT_DIRECTION_TYPE       PORT_DIRECTION,
      /*in */ QUEUING_DISCIPLINE_TYPE   QUEUING_DISCIPLINE,
      /*out*/ QUEUING_PORT_ID_TYPE      *QUEUING_PORT_ID,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE );

extern void SEND_QUEUING_MESSAGE (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*in */ const APEX_BYTE *        MESSAGE_ADDR,       /* by reference */
      /*in */ MESSAGE_SIZE_TYPE         LENGTH,
      /*in */ SYSTEM_TIME_TYPE          TIME_OUT,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE);

extern void RECEIVE_QUEUING_MESSAGE (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*in */ SYSTEM_TIME_TYPE          TIME_OUT,
      /*out*/ MESSAGE_ADDR_TYPE         MESSAGE_ADDR,
      /*out*/ MESSAGE_SIZE_TYPE         *LENGTH,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE );

extern void GET_QUEUING_PORT_ID (
      /*in */ const QUEUING_PORT_NAME_TYPE    QUEUING_PORT_NAME,
      /*out*/ QUEUING_PORT_ID_TYPE      *QUEUING_PORT_ID,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE );

extern void GET_QUEUING_PORT_STATUS (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*out*/ QUEUING_PORT_STATUS_TYPE *QUEUING_PORT_STATUS,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE );

extern void CLEAR_QUEUING_PORT (
      /*in */ QUEUING_PORT_ID_TYPE      QUEUING_PORT_ID,
      /*out*/ RETURN_CODE_TYPE          *RETURN_CODE );
/** @endprototypes */

#endif

#endif
