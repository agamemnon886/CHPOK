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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/bsp.c to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: includes
 * <bsp/bsp.h>, which declares the functions defined here.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/bsp.c (the board support packages are in kernel/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_bsp_init() is declared in
 * <asp/arch.h>.
 */

/**
 * @file
 * Board initialization of the x86_64 QEMU board: the consoles, the
 * interrupt controller and the timer.
 */

#include "cons.h"
#include "pit.h"
#include "pic.h"
#include <asp/arch.h>
#include <asp/entries.h>

#include <assert.h>
#include <bsp/bsp.h>

/**
 * @funcname ja_bsp_init
 *
 * @description
 * Initializes the board when the kernel starts: the consoles, the 8259
 * interrupt controllers and the PIT timer, in this order.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_X86_64_JA_BSP_INIT_01}: @p ja_bsp_init() shall initialize
 *   the board when the kernel starts: first the consoles, then the interrupt
 *   controllers, then the timer.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_BOOT_003, SRQ_JET_BSP_002,
 *     SRQ_JET_BSP_005}
 *   @traces_to{LLRQ_BSP_X86_64_JA_BSP_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_X86_64_JA_BSP_INIT_01}: @p ja_bsp_init() shall call, in
 *   this order, @p jet_console_init_all(), @p pok_pic_init() and
 *   @p pok_x86_qemu_timer_init().
 *   @traced_from{HLRQ_BSP_X86_64_JA_BSP_INIT_01}
 *
 * @design
 * 1. Call @p jet_console_init_all(). @llrref{LLRQ_BSP_X86_64_JA_BSP_INIT_01}
 * 2. Call @p pok_pic_init(). @llrref{LLRQ_BSP_X86_64_JA_BSP_INIT_01}
 * 3. Call @p pok_x86_qemu_timer_init(). @llrref{LLRQ_BSP_X86_64_JA_BSP_INIT_01}
 *
 * @calls
 * - jet_console_init_all()
 * - pok_pic_init()
 * - pok_x86_qemu_timer_init()
 */
void ja_bsp_init (void)
{
   jet_console_init_all();
   pok_pic_init ();
   pok_x86_qemu_timer_init ();
}
