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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; ja_inf_loop() is _Noreturn (a
 * documented Dir 1.2 deviation); pok_arch_init() is declared; deviations
 * are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file and its macros.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: ja_inf_loop() is declared without
 * _Noreturn, a promise that nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: KERNEL_STACK_SIZE_DEFAULT
 * is the size of every stack of the kernel but that of the boot, and a build
 * may define another one (misc/toolchain.py does for SANITIZE=1, COVERAGE=1).
 * ja_bsp_init() and process_syscall(), which x86_64 and arm64 both have, are
 * declared here; pok_arch_init() is declared once.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names a file of the
 * build with make instead of one of the build with SCons; moved from
 * kernel/include/asp/arch.h; the comments name the files by their new places.
 */

/* Unsorted arch-specific functions. */

#ifndef JET_ASP_ARCH_H
#define JET_ASP_ARCH_H

#include <types.h>
#include <asp/cswitch.h>

// TODO: Where should be that definition?

/**
 * @macroname KERNEL_STACK_SIZE_DEFAULT
 *
 * @description
 * The size of each stack of the kernel but that of the boot, in bytes: of the
 * kernel stacks of the processes and of the partitions, and of the stacks of
 * the idle partition, of the monitor, of the GDB server and of the idle state.
 * An interrupt of the kernel uses the stack of the code that it interrupts. A
 * build may define another size. TODO: Where should be that definition?
 */
#ifndef KERNEL_STACK_SIZE_DEFAULT
#define KERNEL_STACK_SIZE_DEFAULT 8192
#endif

/*
 * Disable interrupts
 */
/** @prototypes */
void ja_preempt_disable (void);

/*
 * Enable interrupts
 */
void ja_preempt_enable (void);

/*
 * Returns true if interrupts are enabled
 */
pok_bool_t ja_preempt_enabled(void);

/*
 * Function that do nothing. Useful for the idle task for example. It never
 * returns.
 */
void ja_inf_loop(void);

/* Architecture initialization, called from the boot code (entry.S). */
void pok_arch_init(void);

/*
 * Initialize all board-specific stuff. Each board defines it (jetos/bsps), and
 * pok_arch_init() calls it, on arm64 with the MMU enabled.
 */
void ja_bsp_init(void);

/*
 * Handle a syscall from user space, whose arguments are in the registers of the
 * frame. The interrupt handler of each architecture calls it.
 */
void process_syscall(interrupt_frame* frame);

/*
 * reset cpu
 */
void ja_cpu_reset(void);

/** @endprototypes */

#endif /* !__POK_ARCH_H__ */
