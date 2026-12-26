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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; deviations
 * are documented where a guideline can't be followed.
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
 * UDP_IP_SENDER.h (it was UDP_IP_SENDER_gen.h).
 */

/**
 * @file
 * The UDP_IP_SENDER component: UDP and IPv4 headers are added before the
 * payload (in the room reserved for them), and the packet goes to the out
 * port.
 */

#include <net/byteorder.h>
#include <net/ip.h>
#include <net/udp.h>

#include <stdio.h>

#include "UDP_IP_SENDER.h"

/**
 * @funcname fill_in_udp_ip_header
 *
 * @description
 * Fills in the IPv4 header (with its checksum) and the UDP header (no checksum)
 * of a packet, from the component's addresses and ports.
 *
 * @params
 * @table
 * @row{state, UDP_IP_SENDER_state *, [in] The component's state.}
 * @row{packet, udp_ip_packet_t *, [in,out] The packet.}
 * @row{payload_size, size_t, [in] The size of the payload.}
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
 * 1. Set @p{packet->ip_hdr.version_len} to @p{0x45U}.
 * 2. Set @p{packet->ip_hdr.dscp} to @p 0.
 * 3. Call @p hton16() with the argument
 *    @p{sizeof(ip_hdr_t) + sizeof(udp_hdr_t) + payload_size}, and store
 *    the result in @p{packet->ip_hdr.length}.
 * 4. Set @p{packet->ip_hdr.checksum} to @p 0.
 * 5. Set @p{packet->ip_hdr.id} to @p 0.
 * 6. Set @p{packet->ip_hdr.offset} to @p 0.
 * 7. Set @p{packet->ip_hdr.ttl} to @p 32.
 * 8. Set @p{packet->ip_hdr.proto} to @p{IPPROTO_UDP}.
 * 9. Call @p hton32() with the argument @p{state->src_ip}, and store the result
 *    in @p{packet->ip_hdr.src}.
 * 10. Call @p hton32() with the argument @p{state->dst_ip}, and store the
 *     result in @p{packet->ip_hdr.dst}.
 * 11. Call @p ip_hdr_checksum() with the address of @p{packet->ip_hdr}, and
 *     store the result in @p{packet->ip_hdr.checksum}.
 * 12. Call @p hton16() with the argument @p{state->src_port}, and store the
 *     result in @p{packet->udp_hdr.src_port}.
 * 13. Call @p hton16() with the argument @p{state->dst_port}, and store the
 *     result in @p{packet->udp_hdr.dst_port}.
 * 14. Call @p hton16() with the argument
 *     @p{payload_size + sizeof(udp_hdr_t)}, and store the result in
 *     @p{packet->udp_hdr.length}.
 * 15. Set @p{packet->udp_hdr.checksum} to @p 0.
 *
 * @calls
 * - hton16()
 * - hton32()
 * - ip_hdr_checksum()
 */
static void fill_in_udp_ip_header(
        UDP_IP_SENDER_state *state,
        udp_ip_packet_t *packet,
        size_t payload_size
        )
{
    // ...next, IP heaader
    packet->ip_hdr.version_len = 0x45U; // IPv4, 5 32-bit words
    packet->ip_hdr.dscp = 0;
    packet->ip_hdr.length = hton16(
            sizeof(ip_hdr_t) +
            sizeof(udp_hdr_t) +
            payload_size
    );
    packet->ip_hdr.checksum = 0; // it's filled in just below
    packet->ip_hdr.id = 0;
    packet->ip_hdr.offset = 0;
    packet->ip_hdr.ttl = 32;
    packet->ip_hdr.proto = IPPROTO_UDP;
    packet->ip_hdr.src = hton32(state->src_ip);
    packet->ip_hdr.dst = hton32(state->dst_ip);

    packet->ip_hdr.checksum = ip_hdr_checksum(&packet->ip_hdr);

    // ... and UDP header
    packet->udp_hdr.src_port = hton16(state->src_port);
    packet->udp_hdr.dst_port = hton16(state->dst_port);
    packet->udp_hdr.length = hton16(payload_size + sizeof(udp_hdr_t));
    packet->udp_hdr.checksum = 0; // no checksum
}

/**
 * @funcname udp_ip_send
 *
 * @description
 * The send operation of the component: adds the UDP and IPv4 headers before the
 * payload and sends the packet to the component's destination MAC address.
 *
 * @params
 * @table
 * @row{self, UDP_IP_SENDER *, [in] The component.}
 * @row{payload, char *, [in,out] The payload.}
 * @row{payload_size, size_t, [in] Its size.}
 * @row{max_backstep, size_t, [in] The room before the payload for the headers.}
 * @endtable
 *
 * @return The result of the out port, or EINVAL if there is no room for the
 *         headers.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{udp_packet, void *, The packet}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p max_backstep is less than @p{UDP_IP_HEADER_SIZE}:
 *    1. Return @p{EINVAL}.
 * 2. Set @p udp_packet to @p{payload - UDP_IP_HEADER_SIZE}.
 * 3. Call @p fill_in_udp_ip_header() with the arguments the address of
 *    @p{self->state}, @p udp_packet and @p payload_size.
 * 4. Call @p UDP_IP_SENDER_call_portB_mac_send() with the arguments @p self,
 *    @p udp_packet, @p{payload_size + UDP_IP_HEADER_SIZE},
 *    @p{max_backstep - UDP_IP_HEADER_SIZE}, @p{self->state.dst_mac} and
 *    @p{ETH_P_IP}, and return its result.
 *
 * @calls
 * - fill_in_udp_ip_header()
 * - UDP_IP_SENDER_call_portB_mac_send()
 */
int32_t udp_ip_send(
        UDP_IP_SENDER *self,
        char *payload,
        size_t payload_size,
        size_t max_backstep
        )
{
    if (max_backstep < UDP_IP_HEADER_SIZE) {
        return EINVAL;
    }

    void *udp_packet = payload - UDP_IP_HEADER_SIZE;
    fill_in_udp_ip_header(
        &self->state,
        udp_packet,
        payload_size
    );

    return UDP_IP_SENDER_call_portB_mac_send(self,
            udp_packet,
            payload_size + UDP_IP_HEADER_SIZE,
            max_backstep - UDP_IP_HEADER_SIZE,
            self->state.dst_mac,
            ETH_P_IP);
}

/**
 * @funcname udp_ip_flush
 *
 * @description
 * The flush operation of the component: flushes the out port.
 *
 * @params
 * @table
 * @row{self, UDP_IP_SENDER *, [in] The component.}
 * @endtable
 *
 * @return The result of the out port.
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
 * 1. Call @p UDP_IP_SENDER_call_portB_flush() with the argument @p self, and
 *    return its result.
 *
 * @calls
 * - UDP_IP_SENDER_call_portB_flush()
 */
int32_t udp_ip_flush(UDP_IP_SENDER *self) {
    return UDP_IP_SENDER_call_portB_flush(self);
}
