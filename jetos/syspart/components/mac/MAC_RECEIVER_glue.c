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
 * removed, and was called MAC_RECEIVER_gen.c. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

/**
 * @file
 * The glue code of the component MAC_RECEIVER: the wrappers of its in ports,
 * the calls of its out ports, and its init and activity functions.
 */

#include <lib/common.h>

#include "MAC_RECEIVER.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): a port passes the component as
 * a self_t * (void *), which the wrappers convert to the type of the component.
 */

/**
 * @funcname wrapper_mac_receive
 *
 * @description
 * The handle operation of the in port portA: calls mac_receive() of the
 * component.
 *
 * @params
 * @table
 * @row{self, self_t *, [in] The component.}
 * @row{data, const char *, [in] The frame.}
 * @row{len, size_t, [in] Its length.}
 * @endtable
 *
 * @return The result of mac_receive().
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
 * 1. Call @p mac_receive() with the arguments @p{(MAC_RECEIVER *)self}, @p data
 *    and @p len, and return its result.
 *
 * @calls
 * - mac_receive()
 */
static int32_t wrapper_mac_receive(self_t *self, const char *data, size_t len)
{
    return mac_receive((MAC_RECEIVER *)self, data, len);
}

/**
 * @funcname MAC_RECEIVER_call_port_UDP_handle
 *
 * @description
 * Calls the handle operation of the component that is linked to the out port
 * port_UDP. A port that isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, MAC_RECEIVER *, [in] The component.}
 * @row{msg, const char *, [in] The message.}
 * @row{size, size_t, [in] Its size.}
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
 * 1. If @p{self->out.port_UDP.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port port_UDP of component "}
 *       @p{"MAC_RECEIVER was not initialized\n"}.
 * 2. Call the function @p{self->out.port_UDP.ops->handle} with the arguments
 *    @p{self->out.port_UDP.owner}, @p msg and @p size, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.port_UDP.ops->handle()` (indirect)
 */
int32_t MAC_RECEIVER_call_port_UDP_handle(MAC_RECEIVER *self, const char *msg,
    size_t size)
{
    if (self->out.port_UDP.ops == NULL) {
        (void) printf("WRONG CONFIG: out port port_UDP of component "
                      "MAC_RECEIVER was not initialized\n");
        // fatal_error?
    }
    return self->out.port_UDP.ops->handle(self->out.port_UDP.owner, msg, size);
}

/**
 * @funcname MAC_RECEIVER_call_port_ARP_handle
 *
 * @description
 * Calls the handle operation of the component that is linked to the out port
 * port_ARP. A port that isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, MAC_RECEIVER *, [in] The component.}
 * @row{msg, const char *, [in] The message.}
 * @row{size, size_t, [in] Its size.}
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
 * 1. If @p{self->out.port_ARP.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port port_ARP of component "}
 *       @p{"MAC_RECEIVER was not initialized\n"}.
 * 2. Call the function @p{self->out.port_ARP.ops->handle} with the arguments
 *    @p{self->out.port_ARP.owner}, @p msg and @p size, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.port_ARP.ops->handle()` (indirect)
 */
int32_t MAC_RECEIVER_call_port_ARP_handle(MAC_RECEIVER *self, const char *msg,
    size_t size)
{
    if (self->out.port_ARP.ops == NULL) {
        (void) printf("WRONG CONFIG: out port port_ARP of component "
                      "MAC_RECEIVER was not initialized\n");
        // fatal_error?
    }
    return self->out.port_ARP.ops->handle(self->out.port_ARP.owner, msg, size);
}

/**
 * @funcname __MAC_RECEIVER_init__
 *
 * @description
 * Initializes the component (from the glue code at partition start): the
 * operations of its in ports.
 *
 * @params
 * @table
 * @row{self, MAC_RECEIVER *, [out] The component.}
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
 * 1. Set @p{self->in.portA.ops.handle} to @p{wrapper_mac_receive}.
 *
 * @calls
 * None.
 */
void __MAC_RECEIVER_init__(MAC_RECEIVER *self)
{
    self->in.portA.ops.handle = wrapper_mac_receive;
}

/**
 * @funcname __MAC_RECEIVER_activity__
 *
 * @description
 * One step of the component's activity (called in the loop of the glue code):
 * the component has none.
 *
 * @params
 * @table
 * @row{self, MAC_RECEIVER *, [in] The component.}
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
void __MAC_RECEIVER_activity__(MAC_RECEIVER *self)
{
    (void) self; // the component has no activity
}
