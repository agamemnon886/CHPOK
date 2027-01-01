/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented); the Doxygen headers of the static
 * inline functions are plain comments (they are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: hton32() and ntoh32() are plain C,
 * without __builtin_bswap32().
 */

#ifndef POK_NET_BYTEORDER_H
#define POK_NET_BYTEORDER_H

#include <stdint.h>

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

/**
 * @macroname BYTEORDER_BYTE_SHIFT
 *
 * @description
 * By how many bits a byte moves to the place of the next one.
 */
#define BYTEORDER_BYTE_SHIFT 8U

/**
 * @macroname BYTEORDER_TOP_BYTE_SHIFT
 *
 * @description
 * By how many bits the lowest byte of a 32-bit value moves to the place of the
 * highest one: three bytes.
 */
#define BYTEORDER_TOP_BYTE_SHIFT (3U * BYTEORDER_BYTE_SHIFT)

/**
 * @macroname BYTEORDER_SECOND_BYTE_MASK
 *
 * @description
 * The bits of the second lowest byte of a value.
 */
#define BYTEORDER_SECOND_BYTE_MASK 0xff00U

/*
 * Converts a 16-bit value from the CPU's byte order to the network's.
 */
static inline uint16_t hton16(uint16_t x)
{
    return (uint16_t) (((x >> 8) & 0xFFU) |
                       ((x & 0xFFU) << 8));
}

/*
 * Converts a 16-bit value from the network's byte order to the CPU's.
 */
static inline uint16_t ntoh16(uint16_t x)
{
    return hton16(x);
}

/*
 * Converts a 32-bit value from the CPU's byte order to the network's.
 */
static inline uint32_t hton32(uint32_t x)
{
    return (x << BYTEORDER_TOP_BYTE_SHIFT) |
           ((x & BYTEORDER_SECOND_BYTE_MASK) << BYTEORDER_BYTE_SHIFT) |
           ((x >> BYTEORDER_BYTE_SHIFT) & BYTEORDER_SECOND_BYTE_MASK) |
           (x >> BYTEORDER_TOP_BYTE_SHIFT);
}

/*
 * Converts a 32-bit value from the network's byte order to the CPU's.
 */
static inline uint32_t ntoh32(uint32_t x)
{
    return hton32(x);
}


#elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__

/**
 * @macroname F
 *
 * @description
 * Defines the static inline function @p NAME, which returns its argument as it
 * is (byte order conversion on a big endian CPU); undefined after its uses.
 *
 * @params_macro
 * @row{TYPE, @d{The type of the value.}}
 * @row{NAME, @d{The name of the function.}}
 * @endtable
 */
#define F(TYPE, NAME) \
    static inline TYPE NAME(TYPE x) { return x; }

F(uint16_t, hton16)
F(uint16_t, ntoh16)
F(uint32_t, ntoh32)
F(uint32_t, hton32)

#undef F

#else
    #error "unrecognized endianness"
#endif

#endif
