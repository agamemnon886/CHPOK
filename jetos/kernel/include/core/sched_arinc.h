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
 * Modified by Kirill Brazhnikov, 2026-11-03: the syscall jet_resched() is
 * declared here instead of only in the generated syscall map.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: jet_partition_used_time().
 * jet_sched_new_slice().
 */

#ifndef POK_SCHED_ARINC_H
#define POK_SCHED_ARINC_H

#include <core/sched.h>
#include <core/thread.h>

/* 
 * Local scheduler for ARINC partition.
 */

/*
 * Set `invalidate` flag for local scheduler.
 * 
 * This flag can be checked with pok_sched_local_check_invalidated().
 */
/** @prototypes */
void pok_sched_local_invalidate(void);

/*
 * Return true if data for local scheduler has changed.
 * 
 * Clear `invalidate` flag for local scheduler.
 */
pok_bool_t pok_sched_local_check_invalidated(void);


/*
 *  Return true if new time slot is started.
 * 
 * Clear corresponded flag.
 * 
 * DEV: Intended to be used only within local scheduler.
 */
pok_bool_t pok_sched_local_check_slot_started(void);


/*
 * Begins critical section, local to given ARINC partition.
 * 
 * Only preemption between current partition's threads is disabled.
 * 
 * Preemption between partitions and between threads on other partitions
 * is still enabled.
 */
void pok_preemption_local_disable(void);

void pok_preemption_local_enable(void);


/* 
 * Starts main thread and jumps into it.
 * 
 * Used only in partition_arinc.c.
 */
void sched_arinc_start(void);

void pok_sched_arinc_on_event(void);

/*
 * The processor time that the processes of the current partition have used
 * since it started, in nanoseconds. Has to be called by a process of the
 * partition, with preemption disabled.
 */
pok_time_t jet_partition_used_time(void);

/*
 * Begins a new time slice, if the process has time slices. Has to be called
 * with local preemption disabled.
 */
void jet_sched_new_slice(pok_thread_t* t);

/* Syscall: reschedule after leaving an msection (see <uapi/msection.h>). */
int32_t jet_resched(void);
/** @endprototypes */

#endif /* ! POK_SCHED_ARINC_H */
