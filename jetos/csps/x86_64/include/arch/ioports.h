/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/include/arch/ioports.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; deviations are documented where a
 * guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-13: Doxygen comments for the file and
 * its macros; the unused macro JET_ARCH_DECLARE_IO_PORT is removed.
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/include/arch/ioports.h (the CPU support packages are in
 * kernel/csps); the macros call the I/O port functions shared with the
 * hypervisor (include/csps/x86_64/cpu/io.h).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-31: the I/O ports of a
 * partition: ja_io_range_t, ja_io_ports_t, ja_io_ports, JA_HAS_IO_PORTS and
 * JA_IO_RANGES_ARE_APART().
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */


#ifndef POK_X86_64_IOPORTS_H
#define POK_X86_64_IOPORTS_H
#include <stdint.h>

/*
 * The instructions are in the functions that the kernel shares with the
 * hypervisor; the macros below give them the names of the kernel's
 * architecture interface and convert their arguments.
 */
#include <cpu/io.h>

/**
 * @macroname ja_outb
 *
 * @description
 * Writes a byte to an I/O port.
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @row{data, @d{The value written.}}
 * @endtable
 */
#define ja_outb(port, data) x86_outb((uint16_t)(port), (uint8_t)(data))

/**
 * @macroname ja_inb
 *
 * @description
 * Reads a byte from an I/O port: the byte read.
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @endtable
 */
#define ja_inb(port) x86_inb((uint16_t)(port))

/**
 * @macroname ja_outw
 *
 * @description
 * Writes a 16-bit word to an I/O port.
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @row{data, @d{The value written.}}
 * @endtable
 */
#define ja_outw(port, data) \
    x86_outw((uint16_t)(port), (uint16_t)(data))

/**
 * @macroname ja_inw
 *
 * @description
 * Reads a 16-bit word from an I/O port: the word read.
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @endtable
 */
#define ja_inw(port) x86_inw((uint16_t)(port))

/**
 * @macroname ja_outl
 *
 * @description
 * Writes a 32-bit word to an I/O port.
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @row{data, @d{The value written.}}
 * @endtable
 */
#define ja_outl(port, data) \
    x86_outl((uint16_t)(port), (uint32_t)(data))

/**
 * @macroname ja_inl
 *
 * @description
 * Reads a 32-bit word from an I/O port: the word read.
 *
 * @params_macro
 * @row{port, @d{The I/O port.}}
 * @endtable
 */
#define ja_inl(port) x86_inl((uint16_t)(port))

/**
 * @macroname JA_HAS_IO_PORTS
 *
 * @description
 * Whether the processor has I/O ports, which a partition can use: 1.
 */
#define JA_HAS_IO_PORTS 1

/**
 * @macroname JA_IO_RANGES_ARE_APART
 *
 * @description
 * Whether two ranges of I/O ports have no port in common.
 *
 * @params_macro
 * @row{first, @d{The first port of a range.}}
 * @row{last, @d{Its last port.}}
 * @row{base, @d{The first port of the other range.}}
 * @row{n, @d{How many ports the other range has.}}
 * @endtable
 */
#define JA_IO_RANGES_ARE_APART(first, last, base, n) \
    (((last) < (base)) || ((first) > ((base) + ((n) - 1U))))

/**
 * @typename ja_io_range_t
 *
 * @description
 * A range of I/O ports that a partition may use.
 */
typedef struct
{
    uint16_t first; /**< The first port. */
    uint16_t last; /**< The last port, which the partition may use, too. */
} ja_io_range_t;

/**
 * @typename ja_io_ports_t
 *
 * @description
 * The I/O ports that a partition may use.
 */
typedef struct
{
    const ja_io_range_t* ranges; /**< The ranges, or NULL if there are none. */
    uint32_t n; /**< How many ranges there are. */
} ja_io_ports_t;

/*
 * The I/O ports of each user space, in the order of ja_spaces.
 *
 * Should be defined in deployment.c.
 */
extern const ja_io_ports_t ja_io_ports[];

#endif /* POK_X86_64_IOPORTS_H */
