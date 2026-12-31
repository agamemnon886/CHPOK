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
 * kernel/arch/x86/gdt.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file and its macros.
 * Modified by Kirill Brazhnikov, 2026-11-14: the declaration of ja_gdt of
 * kernel/arch/x86_64/gdt.c is moved here; the Doxygen comment of the file is
 * removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/gdt.h (the CPU support packages are in kernel/csps).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-13: the descriptors of ja_gdt and
 * its alignment are macros here (entry.S).
 * Modified by Kirill Brazhnikov, 2026-12-31: ja_tss_set_io_ports().
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef POK_X86_64_GDT_H
#define POK_X86_64_GDT_H

/**
 * @name Segment selectors
 * Segment selectors, see ja_gdt in entry.S.
 * @{
 */

/**
 * @macroname GDT_KERNEL_CODE
 *
 * @description
 * The kernel code segment.
 */
#define GDT_KERNEL_CODE 0x08U

/**
 * @macroname GDT_KERNEL_DATA
 *
 * @description
 * The kernel data segment.
 */
#define GDT_KERNEL_DATA 0x10

/**
 * @macroname GDT_USER_DATA
 *
 * @description
 * The user data segment (RPL 3).
 */
#define GDT_USER_DATA   (0x18 | 3)

/**
 * @macroname GDT_USER_CODE
 *
 * @description
 * The user code segment (RPL 3).
 */
#define GDT_USER_CODE   (0x20 | 3)

/**
 * @macroname GDT_TSS
 *
 * @description
 * The TSS.
 */
#define GDT_TSS         0x28

/** @} */

/**
 * @name Segment descriptors
 * The descriptors of the user segments of ja_gdt (entry.S): flat segments
 * of 4 GiB; those of the kernel are GDT_DESC_CODE64 and GDT_DESC_DATA
 * (<cpu/regs.h>).
 * @{
 */

/**
 * @macroname JA_GDT_DESC_USER_DATA
 *
 * @description
 * The descriptor of @p{GDT_USER_DATA}: writable data, DPL 3.
 */
#define JA_GDT_DESC_USER_DATA   0x00CFF2000000FFFF

/**
 * @macroname JA_GDT_DESC_USER_CODE
 *
 * @description
 * The descriptor of @p{GDT_USER_CODE}: 64-bit code, DPL 3.
 */
#define JA_GDT_DESC_USER_CODE   0x00AFFA000000FFFF

/** @} */

/**
 * @macroname JA_GDT_ALIGN
 *
 * @description
 * The alignment of ja_gdt and of the operand of lgdt that points to it,
 * in bytes: 16.
 */
#define JA_GDT_ALIGN 16


#ifndef __ASSEMBLER__

#include <types.h>
#include <stdint.h>
#include <arch/ioports.h>

/* Load the GDT with its 64-bit address and the TSS. */
/** @prototypes */
void ja_gdt_init(void);

/* Set the kernel stack used for interrupts from user space. */
void ja_tss_set_rsp0(uint64_t rsp0);

/* Allow user mode the I/O ports of a partition, or forbid them again. */
void ja_tss_set_io_ports(const ja_io_ports_t* ports, pok_bool_t is_allowed);

/** @endprototypes */

/* The GDT. Defined in entry.S. */
extern uint64_t ja_gdt[];

#endif /* __ASSEMBLER__ */

#endif /* !POK_X86_64_GDT_H */
