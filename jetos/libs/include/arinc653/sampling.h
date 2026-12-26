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
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_SAMPLING

#include <arinc653/types.h>

/*--------------------------------------------------------------------*/ 
/*                                                                    */ 
/* SAMPLING PORT constant and type definitions and management services*/ 
/*                                                                    */ 
/*--------------------------------------------------------------------*/ 
 
#ifndef APEX_SAMPLING 
#define APEX_SAMPLING 
 
/**
 * @macroname MAX_NUMBER_OF_SAMPLING_PORTS
 *
 * @description
 * The maximum number of sampling ports of a partition
 * (SYSTEM_LIMIT_NUMBER_OF_SAMPLING_PORTS).
 */
#define  MAX_NUMBER_OF_SAMPLING_PORTS   SYSTEM_LIMIT_NUMBER_OF_SAMPLING_PORTS 
 
/**
 * @typename SAMPLING_PORT_NAME_TYPE
 *
 * @description
 * The name of a sampling port.
 */
typedef  NAME_TYPE       SAMPLING_PORT_NAME_TYPE; 
 
/**
 * @typename SAMPLING_PORT_ID_TYPE
 *
 * @description
 * The identifier of a sampling port.
 */
typedef  APEX_INTEGER    SAMPLING_PORT_ID_TYPE; 
 
/**
 * @typename VALIDITY_TYPE
 *
 * @description
 * Whether the last message read from a sampling port is fresh (its age is
 * within the refresh period).
 */
typedef  enum {
   INVALID = 0, /**< The message is too old. */
   VALID = 1 /**< The message is fresh. */
} VALIDITY_TYPE; 
 
/**
 * @typename SAMPLING_PORT_STATUS_TYPE
 *
 * @description
 * The status of a sampling port (GET_SAMPLING_PORT_STATUS()).
 */
typedef struct
{ 
   /**
    * The maximum size of a message.
    */
   MESSAGE_SIZE_TYPE        MAX_MESSAGE_SIZE;
   /**
    * Whether the port sends or receives.
    */
   PORT_DIRECTION_TYPE      PORT_DIRECTION;
   /**
    * The refresh period of the port.
    */
   SYSTEM_TIME_TYPE         REFRESH_PERIOD;
   /**
    * Whether the last message read was fresh.
    */
   VALIDITY_TYPE            LAST_MSG_VALIDITY;
} SAMPLING_PORT_STATUS_TYPE; 
 
/** @prototypes */
extern void CREATE_SAMPLING_PORT ( 
       /*in */ const SAMPLING_PORT_NAME_TYPE    SAMPLING_PORT_NAME, 
       /*in */ MESSAGE_SIZE_TYPE          MAX_MESSAGE_SIZE, 
       /*in */ PORT_DIRECTION_TYPE        PORT_DIRECTION, 
       /*in */ SYSTEM_TIME_TYPE           REFRESH_PERIOD, 
       /*out*/ SAMPLING_PORT_ID_TYPE      *SAMPLING_PORT_ID, 
       /*out*/ RETURN_CODE_TYPE           *RETURN_CODE ); 
 
extern void WRITE_SAMPLING_MESSAGE ( 
       /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID, 
       /*in */ const APEX_BYTE *         MESSAGE_ADDR,     /* by reference */ 
       /*in */ MESSAGE_SIZE_TYPE          LENGTH, 
       /*out*/ RETURN_CODE_TYPE           *RETURN_CODE ); 
 
extern void READ_SAMPLING_MESSAGE ( 
       /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID, 
       /*out*/ MESSAGE_ADDR_TYPE          MESSAGE_ADDR, 
       /*out*/ MESSAGE_SIZE_TYPE          *LENGTH, 
       /*out*/ VALIDITY_TYPE              *VALIDITY, 
       /*out*/ RETURN_CODE_TYPE           *RETURN_CODE ); 
 
extern void GET_SAMPLING_PORT_ID ( 
       /*in */ const SAMPLING_PORT_NAME_TYPE    SAMPLING_PORT_NAME, 
       /*out*/ SAMPLING_PORT_ID_TYPE      *SAMPLING_PORT_ID, 
       /*out*/ RETURN_CODE_TYPE           *RETURN_CODE ); 
 
extern void GET_SAMPLING_PORT_STATUS ( 
       /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID, 
       /*out*/ SAMPLING_PORT_STATUS_TYPE  *SAMPLING_PORT_STATUS, 
       /*out*/ RETURN_CODE_TYPE           *RETURN_CODE ); 
 

extern pok_bool_t SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA(
        /*in */ SAMPLING_PORT_ID_TYPE      SAMPLING_PORT_ID);
/** @endprototypes */
#endif 

#endif
