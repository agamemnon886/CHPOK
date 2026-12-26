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
 * removed, and was called UDP_IP_SENDER_gen.c. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

/**
 * @file
 * The glue code of the component UDP_IP_SENDER: the wrappers of its in ports,
 * the calls of its out ports, and its init and activity functions.
 */

#include <lib/common.h>

#include "UDP_IP_SENDER.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): a port passes the component as
 * a self_t * (void *), which the wrappers convert to the type of the component.
 */

/**
 * @funcname wrapper_udp_ip_send
 *
 * @description
 * The send operation of the in port portA: calls udp_ip_send() of the
 * component.
 *
 * @params
 * @table
 * @row{self, self_t *, [in] The component.}
 * @row{payload, char *, [in,out] The payload.}
 * @row{payload_size, size_t, [in] Its size.}
 * @row{max_backstep, size_t, [in] The room before the payload for the headers.}
 * @endtable
 *
 * @return The result of udp_ip_send().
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
 * 1. Call @p udp_ip_send() with the arguments @p{(UDP_IP_SENDER *)self},
 *    @p payload, @p payload_size and @p max_backstep, and return its result.
 *
 * @calls
 * - udp_ip_send()
 */
static int32_t wrapper_udp_ip_send(self_t *self, char *payload,
    size_t payload_size, size_t max_backstep)
{
    return udp_ip_send((UDP_IP_SENDER *)self, payload, payload_size,
        max_backstep);
}

/**
 * @funcname wrapper_udp_ip_flush
 *
 * @description
 * The flush operation of the in port portA: calls udp_ip_flush() of the
 * component.
 *
 * @params
 * @table
 * @row{self, self_t *, [in] The component.}
 * @endtable
 *
 * @return The result of udp_ip_flush().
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
 * 1. Call @p udp_ip_flush() with the argument @p{(UDP_IP_SENDER *)self}, and
 *    return its result.
 *
 * @calls
 * - udp_ip_flush()
 */
static int32_t wrapper_udp_ip_flush(self_t *self)
{
    return udp_ip_flush((UDP_IP_SENDER *)self);
}

/**
 * @funcname UDP_IP_SENDER_call_portB_mac_send
 *
 * @description
 * Calls the mac_send operation of the component that is linked to the out port
 * portB. A port that isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, UDP_IP_SENDER *, [in] The component.}
 * @row{payload, char *, [in,out] The payload.}
 * @row{payload_size, size_t, [in] Its size.}
 * @row{max_backstep, size_t, [in] The room before the payload for the headers.}
 * @row{dst_mac_addr, uint8_t *, [in] The destination MAC address.}
 * @row{ethertype, ethertype_e, [in] The Ethernet type.}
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
 * 1. If @p{self->out.portB.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port portB of component "}
 *       @p{"UDP_IP_SENDER was not initialized\n"}.
 * 2. Call the function @p{self->out.portB.ops->mac_send} with the arguments
 *    @p{self->out.portB.owner}, @p payload, @p payload_size, @p max_backstep,
 *    @p dst_mac_addr and @p ethertype, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.portB.ops->mac_send()` (indirect)
 */
int32_t UDP_IP_SENDER_call_portB_mac_send(UDP_IP_SENDER *self, char *payload,
    size_t payload_size, size_t max_backstep, uint8_t *dst_mac_addr,
    ethertype_e ethertype)
{
    if (self->out.portB.ops == NULL) {
        (void) printf("WRONG CONFIG: out port portB of component "
                      "UDP_IP_SENDER was not initialized\n");
        // fatal_error?
    }
    return self->out.portB.ops->mac_send(self->out.portB.owner, payload,
        payload_size, max_backstep, dst_mac_addr, ethertype);
}

/**
 * @funcname UDP_IP_SENDER_call_portB_flush
 *
 * @description
 * Calls the flush operation of the component that is linked to the out port
 * portB. A port that isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, UDP_IP_SENDER *, [in] The component.}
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
 * 1. If @p{self->out.portB.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port portB of component "}
 *       @p{"UDP_IP_SENDER was not initialized\n"}.
 * 2. Call the function @p{self->out.portB.ops->flush} with the argument
 *    @p{self->out.portB.owner}, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.portB.ops->flush()` (indirect)
 */
int32_t UDP_IP_SENDER_call_portB_flush(UDP_IP_SENDER *self)
{
    if (self->out.portB.ops == NULL) {
        (void) printf("WRONG CONFIG: out port portB of component "
                      "UDP_IP_SENDER was not initialized\n");
        // fatal_error?
    }
    return self->out.portB.ops->flush(self->out.portB.owner);
}

/**
 * @funcname __UDP_IP_SENDER_init__
 *
 * @description
 * Initializes the component (from the glue code at partition start): the
 * operations of its in ports.
 *
 * @params
 * @table
 * @row{self, UDP_IP_SENDER *, [out] The component.}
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
 * 1. Set @p{self->in.portA.ops.send} to @p{wrapper_udp_ip_send}.
 * 2. Set @p{self->in.portA.ops.flush} to @p{wrapper_udp_ip_flush}.
 *
 * @calls
 * None.
 */
void __UDP_IP_SENDER_init__(UDP_IP_SENDER *self)
{
    self->in.portA.ops.send = wrapper_udp_ip_send;
    self->in.portA.ops.flush = wrapper_udp_ip_flush;
}

/**
 * @funcname __UDP_IP_SENDER_activity__
 *
 * @description
 * One step of the component's activity (called in the loop of the glue code):
 * the component has none.
 *
 * @params
 * @table
 * @row{self, UDP_IP_SENDER *, [in] The component.}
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
void __UDP_IP_SENDER_activity__(UDP_IP_SENDER *self)
{
    (void) self; // the component has no activity
}
