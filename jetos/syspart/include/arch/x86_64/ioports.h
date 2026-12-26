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
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * syspart/include/arch/x86/ioports.h to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros and types are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm; inb(), inw() and inl() are inline functions, not GNU statement
 * expressions.
 */


#ifndef POK_SYSPART_X86_64_IOPORTS_H
#define POK_SYSPART_X86_64_IOPORTS_H
#include <stdint.h>

/**
 * @macroname outb
 *
 * @description
 * Writes the byte @p data to the I/O port @p port (the outb instruction).
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @row{data, @d{The value written.}}
 * @endtable
 */
#define outb(port, data)                                        \
  __asm__ volatile ("outb %b0,%w1"                              \
                    :                                           \
                    : "a" (data), "d" (port))

/*
 * Reads a byte from the I/O port port (below 65536) with the
 * inb instruction and returns it.
 */
static inline uint8_t inb(uint32_t port)
{
    uint8_t res;

    __asm__ volatile ("inb %w1,%0"
                      : "=a" (res)
                      : "d" (port));
    return res;
}

/**
 * @macroname outw
 *
 * @description
 * Writes the 16-bit word @p data to the I/O port @p port (the outw
 * instruction).
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @row{data, @d{The value written.}}
 * @endtable
 */
#define outw(port, data)                                        \
  __asm__ volatile ("outw %w0,%w1"                              \
                    :                                           \
                    : "a" (data), "d" (port))

/*
 * Reads a 16-bit word from the I/O port port (below 65536) with the
 * inw instruction and returns it.
 */
static inline uint16_t inw(uint32_t port)
{
    uint16_t res;

    __asm__ volatile ("inw %w1,%0"
                      : "=a" (res)
                      : "d" (port));
    return res;
}

/**
 * @macroname outl
 *
 * @description
 * Writes the 32-bit word @p data to the I/O port @p port (the outl
 * instruction).
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @row{data, @d{The value written.}}
 * @endtable
 */
#define outl(port, data)                                        \
  __asm__ volatile ("outl %k0,%w1"                              \
                    :                                           \
                    : "a" (data), "d" (port))

/*
 * Reads a 32-bit word from the I/O port port (below 65536) with the
 * inl instruction and returns it.
 */
static inline uint32_t inl(uint32_t port)
{
    uint32_t res;

    __asm__ volatile ("inl %w1,%0"
                      : "=a" (res)
                      : "d" (port));
    return res;
}

#endif /* POK_SYSPART_X86_64_IOPORTS_H */
