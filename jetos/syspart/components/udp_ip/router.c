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
 * Modified by Kirill Brazhnikov, 2026-10-31: printf format fix for
 * 64-bit targets.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: braces around
 * all if/else/loop bodies; discarded results are cast to void; U suffixes
 * for unsigned constants; operands of mixed precedence are parenthesized.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * ret_e (was ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions of the components
 * return int32_t, EOK or an error number of <errno.h>, instead of ret_e, whose
 * constants EOK, EINVAL and EAGAIN were also the names of the error numbers.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the header of the component is
 * ROUTER.h (it was ROUTER_gen.h).
 */

/**
 * @file
 * The ROUTER component: UDP packets go to the out port of their
 * destination IP address and port.
 */

#include <net/byteorder.h>
#include <net/ip.h>
#include <net/udp.h>
#include <stdio.h>

#include "ROUTER.h"

/**
 * @funcname get_ip_port_index
 *
 * @description
 * Returns the index of an (IP address, port) pair in the component's map.
 *
 * @params
 * @table
 * @row{state, ROUTER_state *, [in] The component's state.}
 * @row{ip, uint32_t, [in] The IP address.}
 * @row{port, uint16_t, [in] The port.}
 * @endtable
 *
 * @return The index, or -1 if it isn't there.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cur_pair, udp_ip_pair_t *, The pair}
 * @row{i, size_t, The index of a pair}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p{state->map_ip_port_to_idx_len}, repeat (after each pass: increment
 *    @p i):
 *    1. Set @p cur_pair to the address of @p{state->map_ip_port_to_idx[i]}.
 *    2. If @p{cur_pair->ip} is equal to @p ip and @p{cur_pair->port} is equal
 *       to @p{port}:
 *       1. Return @p{(int32_t) i}.
 * 2. Return @p -1.
 *
 * @calls
 * None.
 */
static int32_t get_ip_port_index(ROUTER_state *state, uint32_t ip, uint16_t port)
{
    for (size_t i = 0U; i < state->map_ip_port_to_idx_len; i++) {
        udp_ip_pair_t *cur_pair = &state->map_ip_port_to_idx[i];
        if ((cur_pair->ip == ip) && (cur_pair->port == port)) {
            return (int32_t) i;
        }
    }
    return -1;
}

/**
 * @funcname receive_packet
 *
 * @description
 * The udp_message_handle operation of the component: passes a packet to the out
 * port of its destination.
 *
 * @params
 * @table
 * @row{self, ROUTER *, [in] The component.}
 * @row{payload, const char *, [in] The UDP payload.}
 * @row{payload_size, size_t, [in] Its size.}
 * @row{ip, uint32_t, [in] The destination IP address.}
 * @row{port, uint16_t, [in] The destination port.}
 * @endtable
 *
 * @return EOK, or EINVAL if the destination isn't in the map.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{idx, int32_t, The index of the destination}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p get_ip_port_index() with the arguments the address of
 *    @p{self->state}, @p ip and @p port, and store the result in @p idx.
 * 2. If @p idx is less than @p 0:
 *    1. Call @p printf() with the arguments
 *       @p{"ROUTER: packet not for us (from %%u.%%u.%%u.%%u:%%d)\n"},
 *       @p{IP_PRINT(ip)}, @p{IP_PRINT(ip)}, @p{IP_PRINT(ip)}, @p{IP_PRINT(ip)}
 *       and @p port.
 *    2. Return @p{EINVAL}.
 * 3. Call @p ROUTER_call_portArray_handle_by_index() with the arguments @p idx,
 *    @p self, @p payload and @p payload_size.
 * 4. Return @p{EOK}.
 *
 * @calls
 * - get_ip_port_index()
 * - printf()
 * - ROUTER_call_portArray_handle_by_index()
 */
int32_t receive_packet(ROUTER *self, const char *payload, size_t payload_size,
    uint32_t ip, uint16_t port)
{
    int32_t idx = get_ip_port_index(&self->state, ip, port);

    if (idx < 0) {
        (void) printf(
            "ROUTER: packet not for us (from %u.%u.%u.%u:%d)\n", IP_PRINT(ip),
                port);
        return EINVAL;
    }
    (void) ROUTER_call_portArray_handle_by_index(
        idx, self, payload, payload_size);

    return EOK;
}
