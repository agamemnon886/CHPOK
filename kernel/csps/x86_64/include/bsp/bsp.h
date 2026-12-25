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
 * kernel/arch/x86/include/bsp/bsp.h to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: #include
 * directives come before the declarations.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/include/bsp/bsp.h (the CPU support packages are in
 * kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_bsp_init(), which every board
 * has, is declared in <asp/arch.h>.
 */

#ifndef JA_X86_64_BSP_BSP_H
#define JA_X86_64_BSP_BSP_H

#include <arch/interrupt_frame.h>

/*
 * Board-specific header should define:
 *
 *  - macro EXCEPTION_TIMER as integer constant
 *    It corresponds to interrupt index of the timer.
 *  - BOARD_RAM_SIZE: amount of RAM (starting at 0), identity-mapped
 *    for the kernel; a multiple of 2 MiB, at most 1 GiB.
 *  - BOARD_PARTITION_PHYS_START: beginning of RAM used for partitions.
 */
#include <board/bsp.h>

/* Called when interrupt from the timer occures. */
/** @prototypes */
void ja_bsp_process_timer(interrupt_frame* frame);
/** @endprototypes */

#endif /* JA_X86_64_BSP_BSP_H */
