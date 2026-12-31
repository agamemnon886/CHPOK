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
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; __user/__kuser are renamed
 * JET_USER/JET_KUSER; U suffixes for unsigned constants.
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file and its macros.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t); the Doxygen comment of the file is removed (header
 * files are not documented).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e. jet_calendar_time() is replaced by
 * jet_boot_calendar_time(), the calendar time at boot.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: JET_NS_PER_SEC;
 * POK_TIMER_FREQUENCY is removed, the timer has no fixed rate any more.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: jet_clock_settime(),
 * jet_calendar_start(), jet_calendar_to_system(), JET_TIME_OVER and
 * JET_CALENDAR_TIME_MAX.
 */

#include <config.h>

#ifndef POK_TIME_H
#define POK_TIME_H

#include <types.h>
#include <errno.h>
#include <common.h>

#include <uapi/time.h>
#include <asp/time.h>

/**
 * @macroname JET_NS_PER_SEC
 *
 * @description
 * How many nanoseconds, the unit of the system time, a second has.
 */
#define JET_NS_PER_SEC 1000000000ULL

/**
 * @macroname JET_CALENDAR_TIME_MAX
 *
 * @description
 * The latest calendar time that can be set, in nanoseconds since the Epoch: 2
 * to the power of 33 seconds, in the year 2242. The clock can then run 20 more
 * years before the nanoseconds don't fit in 64 bits any more.
 */
#define JET_CALENDAR_TIME_MAX 8589934592000000000LL

/**
 * @macroname JET_TIME_OVER
 *
 * @description
 * A system time that has always come: 1 nanosecond after the start of the
 * module. 0 means "no timer" (delayed_event_queue_get_check_time()).
 */
#define JET_TIME_OVER 1

/**
 * @macroname jet_system_time
 *
 * @description
 * Return current system time, in nanoseconds.
 */
#define jet_system_time() ja_system_time()

/**
 * @macroname jet_boot_calendar_time
 *
 * @description
 * Return the calendar time at the start of the module, in seconds since the
 * Epoch.
 */
#define jet_boot_calendar_time() ja_boot_calendar_time()

/** @prototypes */
int32_t pok_clock_gettime (clockid_t clk_id, pok_time_t* JET_USER val);

int32_t jet_time(time_t* JET_USER val);

int32_t jet_clock_settime(clockid_t clk_id, const pok_time_t* JET_USER val);

/*
 * The calendar time at the start of the module, in nanoseconds since the
 * Epoch, as if the calendar time that a partition has set had been right from
 * the start: negative if it was set to a time soon after the Epoch.
 */
pok_time_t jet_calendar_start(void);

/*
 * The system time at which the clock CLOCK_REALTIME shows a time, or
 * JET_TIME_OVER if this was before the start of the module.
 */
pok_time_t jet_calendar_to_system(pok_time_t calendar_time);

/** @endprototypes */

#endif  /* POK_TIME_H */
