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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: discarded
 * results are cast to void; U suffixes for unsigned constants; operands
 * of mixed precedence are parenthesized; deviations are documented where
 * a guideline can't be followed.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: the payload is taken from the
 * packet, after the UDP header (udp_hdr_t has no payload member).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the header of the component is
 * UDP_RECEIVER.h (it was UDP_RECEIVER_gen.h).
 */

/**
 * @file
 * The UDP_RECEIVER component: IPv4 packets are checked and their UDP
 * payload goes to the out port.
 */

#include <net/byteorder.h>
#include <net/ip.h>
#include <net/udp.h>
#include <stdio.h>

#include "UDP_RECEIVER.h"

/*
 * MISRA C:2025 Rule 11.3 deviation (this file): network packets arrive and
 * are built in byte buffers; their headers are accessed through the packed
 * header structures.
 */

/**
 * @funcname udp_receive
 *
 * @description
 * The handle operation of the component: checks the IPv4 header (size, length,
 * checksum, protocol) and the UDP header, then passes the payload with its
 * destination address and port.
 *
 * @params
 * @table
 * @row{self, UDP_RECEIVER *, [in] The component.}
 * @row{data, const char *, [in] The IPv4 packet.}
 * @row{len, size_t, [in] Its length.}
 * @endtable
 *
 * @return The result of the out port, or EINVAL for a bad packet.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ip_hdr, const ip_hdr_t *, The IPv4 header}
 * @row{udp_hdr, const udp_hdr_t *, The UDP header}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p ip_hdr to @p{(const ip_hdr_t *) data}.
 * 2. If @p len is less than @p{sizeof(ip_hdr_t)} or @p len is less than
 *    @p{((size_t) (ip_hdr->version_len & 0xfU) * 4U)}:
 *    1. Call @p printf() with the argument
 *       @p{"UDP_RECEIVER: Received packet is too small "}
 *       @p{"(IP header doesn't fit).\n"}.
 *    2. Return @p{EINVAL}.
 * 3. If @p len is not equal to @p{ntoh16(ip_hdr->length)}:
 *    1. If @p len is greater than @p{ntoh16(ip_hdr->length)}:
 *       1. Call @p ntoh16() with the argument @p{ip_hdr->length}, and store the
 *          result in @p len.
 *    2. Otherwise:
 *       1. Call @p printf() with the argument
 *          @p{"UDP_RECEIVER: Packet length mismatch "}
 *          @p{"(received buffer size vs. "} @p{"specified in IP header).\n"}.
 *       2. Return @p{EINVAL}.
 * 4. Add @p{(ip_hdr->version_len & 0xfU) * 4U} to @p data.
 * 5. Subtract @p{(ip_hdr->version_len & 0xfU) * 4U} from @p len.
 * 6. If @p{ip_hdr_checksum(ip_hdr)} is not equal to @p{0U}:
 *    1. Call @p printf() with the argument
 *       @p{"UDP_RECEIVER: Discarded IP packet with incorrect "}
 *       @p{"header checksum.\n"}.
 *    2. Return @p{EINVAL}.
 * 7. If @p{ip_hdr->proto} is not equal to @p{IPPROTO_UDP}:
 *    1. Call @p printf() with the argument @p{"UDP_RECEIVER: it is not UDP\n"}.
 *    2. Return @p{EINVAL}.
 * 8. If @p len is less than @p{sizeof(udp_hdr_t)}:
 *    1. Call @p printf() with the argument
 *       @p{"UDP_RECEIVER: Received IP packet is too small "}
 *       @p{"(UDP header doesn't fit).\n"}.
 *    2. Return @p{EINVAL}.
 * 9. Set @p udp_hdr to @p{(const udp_hdr_t *) data}.
 * 10. If @p{ntoh16(udp_hdr->length)} is not equal to @p{len}:
 *     1. Call @p printf() with the argument
 *        @p{"UDP_RECEIVER: Packet length mismatch "}
 *        @p{"(received buffer size vs. specified "} @p{"in UDP header).\n"}.
 *     2. Return @p{EINVAL}.
 * 11. Call @p UDP_RECEIVER_call_portB_udp_message_handle() with the arguments
 *     @p self, the address of @p{data[sizeof(udp_hdr_t)]},
 *     @p{len - sizeof(udp_hdr_t)},
 *     @p{ntoh32(ip_hdr->dst)} and @p{ntoh16(udp_hdr->dst_port)}, and return its
 *     result.
 *
 * @calls
 * - printf()
 * - ntoh16()
 * - ip_hdr_checksum()
 * - UDP_RECEIVER_call_portB_udp_message_handle()
 * - ntoh32()
 */
int32_t udp_receive(UDP_RECEIVER *self, const char *data, size_t len)
{
    const ip_hdr_t *ip_hdr = (const ip_hdr_t *) data;

    if ((len < sizeof(ip_hdr_t))
        || (len < ((size_t) (ip_hdr->version_len & 0xfU) * 4U))) {
        (void) printf("UDP_RECEIVER: Received packet is too small "
                      "(IP header doesn't fit).\n");
        return EINVAL;
    }

    if (len != ntoh16(ip_hdr->length)) {
        if (len > ntoh16(ip_hdr->length)) {
            len = ntoh16(ip_hdr->length);
        } else {
            (void) printf("UDP_RECEIVER: Packet length mismatch "
                          "(received buffer size vs. "
                          "specified in IP header).\n");
            return EINVAL;
        }
    }

    data += (ip_hdr->version_len & 0xfU) * 4U;
    len -= (ip_hdr->version_len & 0xfU) * 4U;

    if (ip_hdr_checksum(ip_hdr) != 0U) {
        (void) printf("UDP_RECEIVER: Discarded IP packet with incorrect "
                      "header checksum.\n");
        return EINVAL;
    }

    if (ip_hdr->proto != IPPROTO_UDP) {
        (void) printf("UDP_RECEIVER: it is not UDP\n");
        return EINVAL;
    }

    if (len < sizeof(udp_hdr_t)) {
        (void) printf("UDP_RECEIVER: Received IP packet is too small "
                      "(UDP header doesn't fit).\n");
        return EINVAL;
    }

    const udp_hdr_t *udp_hdr = (const udp_hdr_t *) data;

    if (ntoh16(udp_hdr->length) != len) {
        (void) printf("UDP_RECEIVER: Packet length mismatch "
                      "(received buffer size vs. specified "
                      "in UDP header).\n");
        return EINVAL;
    }

    return UDP_RECEIVER_call_portB_udp_message_handle(self,
            &data[sizeof(udp_hdr_t)],
            len - sizeof(udp_hdr_t),
            ntoh32(ip_hdr->dst),
            ntoh16(udp_hdr->dst_port));
}
