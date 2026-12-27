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
 * Modified by Kirill Brazhnikov, 2026-11-04: ja_system_time_stop() and
 * ja_system_time_resume() stop the system time while the GDB server holds
 * the system.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: ja_calendar_time() is replaced by
 * ja_boot_calendar_time(), the calendar time at boot: the kernel adds the
 * system time.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: ja_timer_set().
 */

#ifndef JET_ASP_TIME_H
#define JET_ASP_TIME_H

#include <config.h>
#include <types.h>
#include <uapi/time.h>

/* Return current system time. */
/** @prototypes */
pok_time_t ja_system_time(void);

/*
 * Let the timer of the board interrupt once, at this system time (not before),
 * or at once if it has passed. This replaces a time that was set before. If the
 * time is far away, the interrupt may come earlier; the kernel then sets the
 * timer again. Has to be called with interrupts disabled.
 */
void ja_timer_set(pok_time_t time);

/* Return the calendar time at the start of the module (seconds since Epoch). */
time_t ja_boot_calendar_time(void);
/** @endprototypes */

#ifdef POK_NEEDS_GDB
/*
 * Stop the system time while the GDB server holds the system, and let it
 * go on from the same value when the system resumes, so that time slots,
 * deadlines and timers don't expire because of debugging.
 */
/** @prototypes */
void ja_system_time_stop(void);
void ja_system_time_resume(void);
/** @endprototypes */
#endif /* POK_NEEDS_GDB */


#endif /* JET_ASP_TIME_H */
