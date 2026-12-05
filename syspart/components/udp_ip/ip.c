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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: U suffixes for
 * unsigned constants; operands of mixed precedence are parenthesized; the
 * header checksum reads the header as bytes (the 16-bit words of the
 * packed header may be unaligned).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the struct types are used by their
 * typedef names.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * The IPv4 header checksum of the UDP/IP components.
 */

#include <net/ip.h>

/**
 * @funcname ip_hdr_checksum
 *
 * @description
 * Returns the checksum of an IPv4 header: the one's complement of the one's
 * complement sum of its 16-bit words. The header is read as bytes (its words
 * may be unaligned in the packed structure), each word assembled in the byte
 * order of the CPU (little-endian), as a uint16_t load did.
 *
 * @params
 * @table
 * @row{ip_hdr, const ip_hdr_t *, [in] The header.}
 * @endtable
 *
 * @return The checksum (0 for a header with a correct checksum).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{acc, uint32_t, The sum}
 * @row{bytes, const uint8_t *, The header, as bytes}
 * @row{folded, uint32_t, The sum, folded into 16 bits}
 * @row{i, uint32_t, The index of a word}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p acc to @p 0.
 * 2. Set @p bytes to @p{(const uint8_t *) ip_hdr}.
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p{((ip_hdr->version_len & 0xfU) * 2U)}, repeat (after each pass:
 *    increment @p i):
 *    1. Add
 *       @p{(uint32_t) bytes[2U * i] | ((uint32_t) bytes[(2U * i) + 1U] << 8)}
 *       to @p acc.
 * 4. Set @p folded to @p{(acc & 0xFFFFU) + (acc >> 16)}.
 * 5. Return @p{(uint16_t) ~folded}.
 *
 * @calls
 * None.
 */
uint16_t ip_hdr_checksum(const ip_hdr_t *ip_hdr)
{
    uint32_t acc = 0;

    // The header is read as bytes (Rule 11.3 allows a pointer to a
    // character type): its 16-bit words may be unaligned in the packed
    // structure. Each word is assembled in the byte order of the CPU
    // (little-endian on x86_64 and arm64), as a uint16_t load did.
    const uint8_t *bytes = (const uint8_t *) ip_hdr;

    uint32_t i;
    for (i = 0U; i < ((ip_hdr->version_len & 0xfU) * 2U); i++) {
        acc += (uint32_t) bytes[2U * i]
               | ((uint32_t) bytes[(2U * i) + 1U] << 8);
    }

    uint32_t folded = (acc & 0xFFFFU) + (acc >> 16);
    return (uint16_t) ~folded;
}
