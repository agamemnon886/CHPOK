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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; deviations are documented where a
 * guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: pok_time_get()
 * checks the result of the system call (it returned an uninitialized
 * value on failure); deviations are documented where a guideline can't be
 * followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t); the Doxygen comment of the file is removed (header
 * files are not documented); the Doxygen headers of the static inline functions
 * are plain comments (they are not documented).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e. pok_time_get() (GET_TIME) reads CLOCK_MONOTONIC, the
 * system time, as CLOCK_REALTIME gives the calendar time now.
 * __libc_time_init() records the start of the partition for clock().
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE). Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: the function declarations are
 * hidden from Doxygen (\cond), which would otherwise document the functions a
 * second time, in the section of this header.
 * Modified by Kirill Brazhnikov, 2026-12-06: it includes <uapi/jetos_errno.h>
 * for the POK_ERRNO_* codes instead of <errno.h>, which is now the <errno.h>
 * of POSIX.1-2024.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */


#ifndef POK_TIME_H
#define POK_TIME_H

#include <core/dependencies.h>

#include <types.h>
#include <errno.h>
#include <core/syscall.h>
/*
 * MISRA C:2025 Rule 21.10 deviation: only CLOCK_REALTIME is used from JetOS's
 * own <time.h>; none of the time and date functions.
 */
#include <time.h>

/*
 * Compute a deadline from now according to the first parameter.
 * This function is a facility to compute tasks' deadline.
 */
/** @prototypes */
int32_t pok_time_compute_deadline (const pok_time_t relative,
    pok_time_t* absolute);

/* Records the start of the partition for clock() (libc/time). */
void __libc_time_init(void);
/** @endprototypes */

/*
 * Returns the number of nanoseconds since the system started: the time of
 * the monotonic clock (the clock_gettime syscall for CLOCK_MONOTONIC).
 */
static inline pok_time_t pok_time_get(void)
{
    pok_time_t res;

    /*
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    if (pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t)CLOCK_MONOTONIC,
                     (uintptr_t)&res) != EOK) {
        res = 0; // The time is not available.
    }

    return res;
}

/**
 * @macroname pok_thread_replenish
 *
 * @description
 * The name of the system call pok_sched_replenish() in the libraries.
 */
#define pok_thread_replenish pok_sched_replenish

#endif  /* POK_TIME_H */
