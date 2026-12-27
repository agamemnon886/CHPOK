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
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comment of jet_on_tick(): the
 * timer interrupts when it was set to.
 */

/*
 * Unlike to other headers in asp, functions in which should be defined
 * in arch-dependent code and used by arch-independent one,
 * this header declares functions which should be defined in
 * arch-independent code and called from arch-dependent one at specific
 * execution points.
 */

#ifndef JET_ASP_ENTRIES_H
#define JET_ASP_ENTRIES_H

/*
 * Starts the kernel.
 *
 * This function should be called after everything is ready for
 * start OS.
 */
/** @prototypes */
void jet_boot(void);

/* 
 * Initialize main and debug consoles with their default values (provided by arch).
 * 
 * Any stream which is not supported by arch is set to 'jet_stream_null'.
 * 
 * Should be called before 'jet_boot'.
 */
void jet_console_init_all(void);

/*
 * Should be called at each interrupt of the timer (ja_timer_set()), with
 * interrupts disabled.
 */
void jet_on_tick(void);
/** @endprototypes */


#endif /* JET_ASP_ENTRIES_H */
