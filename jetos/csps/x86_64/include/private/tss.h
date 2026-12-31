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
 * kernel/arch/x86/tss.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-13: Doxygen comments for the file and
 * its types (with their members).
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/tss.h (the CPU support packages are in kernel/csps).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-31: tss_segment_t, the
 * TSS with its I/O permission bitmap.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef POK_X86_64_TSS_H
#define POK_X86_64_TSS_H

#include <types.h>

/**
 * @typename tss_t
 *
 * @description
 * 64-bit task state segment: only stack pointers are used.
 */
typedef struct
{
   uint32_t reserved0; /**< Reserved. */
   uint64_t rsp0; /**< The stack pointer for interrupts from user mode. */
   uint64_t rsp1; /**< The stack pointer for ring 1 (not used). */
   uint64_t rsp2; /**< The stack pointer for ring 2 (not used). */
   uint64_t reserved1; /**< Reserved. */
   uint64_t ist[7]; /**< The interrupt stack table (not used). */
   uint64_t reserved2; /**< Reserved. */
   uint16_t reserved3; /**< Reserved. */
   uint16_t iomap_base; /**< The offset of the I/O permission bitmap. */
} __attribute__((packed)) tss_t;

/**
 * @name I/O permission bitmap
 * The bitmap behind the TSS has a bit for each I/O port. If the bit is 1, user
 * mode may not use the port.
 * @{
 */

/**
 * @macroname TSS_IO_PORTS
 *
 * @description
 * The number of the I/O ports of the processor.
 */
#define TSS_IO_PORTS 65536U

/**
 * @macroname TSS_PORTS_PER_BYTE
 *
 * @description
 * How many ports a byte of the bitmap has bits for.
 */
#define TSS_PORTS_PER_BYTE 8U

/**
 * @macroname TSS_IO_BITMAP_SIZE
 *
 * @description
 * The size of the bitmap in bytes, with one more byte at its end: for each port
 * the processor reads two bytes.
 */
#define TSS_IO_BITMAP_SIZE ((TSS_IO_PORTS / TSS_PORTS_PER_BYTE) + 1U)

/** @} */

/**
 * @typename tss_segment_t
 *
 * @description
 * The TSS with its I/O permission bitmap.
 */
typedef struct
{
   tss_t tss; /**< The TSS. */
   uint8_t io_bitmap[TSS_IO_BITMAP_SIZE]; /**< The bitmap. */
} __attribute__((packed)) tss_segment_t;

#endif /* !POK_X86_64_TSS_H */
