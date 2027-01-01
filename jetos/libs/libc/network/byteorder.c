/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

// htonl(), htons(), ntohl() and ntohs() of libc.

/**
 * @file
 * htonl(), htons(), ntohl() and ntohs().
 */

#include <stdint.h>
#include <netinet/in.h>
#include "network_internal.h"

/*
	The network sends the highest byte first. Both processors of JetOS keep
	the lowest one first, so the bytes change their order, and it is the
	same in both directions.
*/
/**
 * @funcname htonl
 *
 * @description
 * Changes the order of the bytes of a 32-bit number from that of the processor
 * to that of the network (POSIX).
 *
 * @params
 * @table
 * @row{hostlong, uint32_t, [in] The number.}
 * @endtable
 *
 * @return The number in the other order.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BYTEORDER_HTONL_01}: @p htonl() shall return the one that
 *   has in the memory the bytes of @p hostlong in network byte order, the
 *   highest one first.
 *   @traced_from{SRQ_LIBC_NET_001}
 *   @traces_to{LLRQ_LIBC_BYTEORDER_HTONL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BYTEORDER_HTONL_01}: @p htonl() shall return @p hostlong
 *   with its 4 bytes in the opposite order.
 *   @traced_from{HLRQ_LIBC_BYTEORDER_HTONL_01}
 *
 * @design
 * 1. Return @p{(hostlong << TOP_BYTE_SHIFT) | ((hostlong & SECOND_BYTE_MASK) <<
 *    BYTE_SHIFT) | ((hostlong >> BYTE_SHIFT) & SECOND_BYTE_MASK) | (hostlong >>
 *    TOP_BYTE_SHIFT)}. @llrref{LLRQ_LIBC_BYTEORDER_HTONL_01}
 *
 * @calls
 * None.
 */
uint32_t htonl(uint32_t hostlong)
{
    return (hostlong << TOP_BYTE_SHIFT) |
           ((hostlong & SECOND_BYTE_MASK) << BYTE_SHIFT) |
           ((hostlong >> BYTE_SHIFT) & SECOND_BYTE_MASK) |
           (hostlong >> TOP_BYTE_SHIFT);
}

/**
 * @funcname htons
 *
 * @description
 * Changes the order of the bytes of a 16-bit number from that of the processor
 * to that of the network (POSIX).
 *
 * @params
 * @table
 * @row{hostshort, uint16_t, [in] The number.}
 * @endtable
 *
 * @return The number in the other order.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{number, const uint32_t, The number, in a type whose bits a shift keeps.}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BYTEORDER_HTONS_01}: @p htons() shall return the one that
 *   has in the memory the bytes of @p hostshort in network byte order, the
 *   highest one first.
 *   @traced_from{SRQ_LIBC_NET_001}
 *   @traces_to{LLRQ_LIBC_BYTEORDER_HTONS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BYTEORDER_HTONS_01}: @p htons() shall return @p hostshort
 *   with its 2 bytes in the opposite order.
 *   @traced_from{HLRQ_LIBC_BYTEORDER_HTONS_01}
 *
 * @design
 * 1. Set @p number to @p hostshort. @llrref{LLRQ_LIBC_BYTEORDER_HTONS_01}
 * 2. Return the lowest 16 bits of
 *    @p{(number << BYTE_SHIFT) | (number >> BYTE_SHIFT)}.
 *    @llrref{LLRQ_LIBC_BYTEORDER_HTONS_01}
 *
 * @calls
 * None.
 */
uint16_t htons(uint16_t hostshort)
{
    const uint32_t number = hostshort;

    return (uint16_t)((number << BYTE_SHIFT) | (number >> BYTE_SHIFT));
}

/**
 * @funcname ntohl
 *
 * @description
 * Changes the order of the bytes of a 32-bit number from that of the network to
 * that of the processor (POSIX).
 *
 * @params
 * @table
 * @row{netlong, uint32_t, [in] The number.}
 * @endtable
 *
 * @return The number in the other order.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BYTEORDER_NTOHL_01}: @p ntohl() shall return the one whose
 *   bytes, the highest one first, are those of @p netlong in the memory.
 *   @traced_from{SRQ_LIBC_NET_001}
 *   @traces_to{LLRQ_LIBC_BYTEORDER_NTOHL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BYTEORDER_NTOHL_01}: @p ntohl() shall return @p netlong
 *   with its 4 bytes in the opposite order.
 *   @traced_from{HLRQ_LIBC_BYTEORDER_NTOHL_01}
 *
 * @design
 * 1. Call @p htonl() with the argument @p netlong, and return its result.
 *    @llrref{LLRQ_LIBC_BYTEORDER_NTOHL_01}
 *
 * @calls
 * - htonl()
 */
uint32_t ntohl(uint32_t netlong)
{
    return htonl(netlong);
}

/**
 * @funcname ntohs
 *
 * @description
 * Changes the order of the bytes of a 16-bit number from that of the network to
 * that of the processor (POSIX).
 *
 * @params
 * @table
 * @row{netshort, uint16_t, [in] The number.}
 * @endtable
 *
 * @return The number in the other order.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BYTEORDER_NTOHS_01}: @p ntohs() shall return the one whose
 *   bytes, the highest one first, are those of @p netshort in the memory.
 *   @traced_from{SRQ_LIBC_NET_001}
 *   @traces_to{LLRQ_LIBC_BYTEORDER_NTOHS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BYTEORDER_NTOHS_01}: @p ntohs() shall return @p netshort
 *   with its 2 bytes in the opposite order.
 *   @traced_from{HLRQ_LIBC_BYTEORDER_NTOHS_01}
 *
 * @design
 * 1. Call @p htons() with the argument @p netshort, and return its result.
 *    @llrref{LLRQ_LIBC_BYTEORDER_NTOHS_01}
 *
 * @calls
 * - htons()
 */
uint16_t ntohs(uint16_t netshort)
{
    return htons(netshort);
}
