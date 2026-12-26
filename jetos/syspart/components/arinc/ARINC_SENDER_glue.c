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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types in
 * the generated code are replaced with the fixed-width types from
 * <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: discarded
 * printf() results are cast to void; the static wrappers aren't named with
 * reserved identifiers.
 *
 * Modified by Kirill Brazhnikov, 2026-11-07: the activity function of a
 * component without an activity discards its unused parameter.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions (the format of the function documentation, see
 * README.md).
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: in @design, each string
 * literal of the "WRONG CONFIG" message is a code span of its own; the
 * parameters' directions come from the interface (args_dir).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * ret_e (was ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function headers use the
 * shorthand commands of misc/docs/Doxyfile.common (@p, @table, @row,
 * @endtable) and name the functions without backticks in @funcname and
 * @calls.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions of the components
 * return int32_t, EOK or an error number of <errno.h>, instead of ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from config.yaml and misc/templates/component.c.tpl, which are
 * removed, and was called ARINC_SENDER_gen.c.
 */

/**
 * @file
 * The glue code of the component ARINC_SENDER: the wrappers of its
 * in ports, the calls of its out ports, and its init and activity
 * functions.
 */

#include <lib/common.h>
#include "ARINC_SENDER.h"








/**
 * @funcname ARINC_SENDER_call_portA_send
 *
 * @description
 * Calls the send operation of the component linked to the out
 * port portA; a port that
 * isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in] The component.}
 * @row{arg1, char *, [in,out] Argument 1 of send.}
 * @row{arg2, size_t, [in] Argument 2 of send.}
 * @row{arg3, size_t, [in] Argument 3 of send.}
 * @endtable
 *
 * @return The result of the operation.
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
 * 1. If @p{self->out.portA.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port portA of component "}
 *       @p{"ARINC_SENDER was not initialized\n"}.
 * 2. Call the function @p{self->out.portA.ops->send} with the arguments
 *    @p{self->out.portA.owner},
 *    @p{arg1},
 *    @p{arg2} and
 *    @p{arg3}, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.portA.ops->send()` (indirect)
 */
      int32_t ARINC_SENDER_call_portA_send(ARINC_SENDER *self, char * arg1, size_t arg2, size_t arg3)
      {
         if (self->out.portA.ops == NULL) {
             (void) printf("WRONG CONFIG: out port portA of component "
                           "ARINC_SENDER was not initialized\n");
             //fatal_error?
         }
         return self->out.portA.ops->send(self->out.portA.owner, arg1, arg2, arg3);
      }
/**
 * @funcname ARINC_SENDER_call_portA_flush
 *
 * @description
 * Calls the flush operation of the component linked to the out
 * port portA; a port that
 * isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in] The component.}
 * @endtable
 *
 * @return The result of the operation.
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
 * 1. If @p{self->out.portA.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port portA of component "}
 *       @p{"ARINC_SENDER was not initialized\n"}.
 * 2. Call the function @p{self->out.portA.ops->flush} with the argument
 *    @p{self->out.portA.owner}, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.portA.ops->flush()` (indirect)
 */
      int32_t ARINC_SENDER_call_portA_flush(ARINC_SENDER *self)
      {
         if (self->out.portA.ops == NULL) {
             (void) printf("WRONG CONFIG: out port portA of component "
                           "ARINC_SENDER was not initialized\n");
             //fatal_error?
         }
         return self->out.portA.ops->flush(self->out.portA.owner);
      }


/**
 * @funcname __ARINC_SENDER_init__
 *
 * @description
 * Initializes the component (from the glue code at partition start): the
 * operations of its in ports, then its init
 * function arinc_sender_init().
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in,out] The component.}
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
 * 1. Call @p arinc_sender_init() with the argument @p self.
 *
 * @calls
 * - arinc_sender_init()
 */
void __ARINC_SENDER_init__(ARINC_SENDER *self)
{

        arinc_sender_init(self);
}

/**
 * @funcname __ARINC_SENDER_activity__
 *
 * @description
 * One step of the component's activity (called in the loop of the glue
 * code): its activity function
 * arinc_sender_activity().
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in,out] The component.}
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
 * 1. Call @p arinc_sender_activity() with the argument @p self.
 *
 * @calls
 * - arinc_sender_activity()
 */
void __ARINC_SENDER_activity__(ARINC_SENDER *self)
{
        arinc_sender_activity(self);
}
