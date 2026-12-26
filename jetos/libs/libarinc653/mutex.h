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
 * Modified by Kirill Brazhnikov, 2026-11-01: derived from
 * libpok/arinc653/semaphore.h for the ARINC 653 mutexes.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; msection_wq_t is used by its typedef name.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: moved from libpok/arinc653/ to
 * libpok/libarinc653/.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 */

#ifndef LIBJET_ARINC_MUTEX_H
#define LIBJET_ARINC_MUTEX_H

#include <config.h>

#ifdef POK_NEEDS_ARINC653_MUTEX
#include <arinc653/types.h>
#include <arinc653/mutex.h>
#include <msection.h>
#include <types.h>

/**
 * @typename arinc_mutex_t
 *
 * @description
 * A mutex of the partition (CREATE_MUTEX()), in the preallocated array
 * arinc_mutexes.
 */
typedef struct {
    MUTEX_NAME_TYPE mutex_name; /**< The name of the mutex. */

    PRIORITY_TYPE priority; /**< Priority ceiling. */
    /**
     * The order of the waiting processes (FIFO or PRIORITY).
     */
    QUEUING_DISCIPLINE_TYPE discipline;

    pok_thread_id_t owner; /**< JET_THREAD_ID_NONE if available. */
    /**
     * How many times the owner has locked the mutex (0: available).
     */
    LOCK_COUNT_TYPE lock_count;
    PRIORITY_TYPE retained_priority; /**< Owner's priority before acquiring. */

    msection_wq_t process_queue; /**< The processes waiting for the mutex. */
} arinc_mutex_t;

/**
 * @macroname MAIN_THREAD_ID
 *
 * @description
 * The ID of the kernel thread of the main process.
 */
#define MAIN_THREAD_ID  0U

/* Preallocated array of mutexes. */
extern arinc_mutex_t* arinc_mutexes;

/* Initializes the mutex subsystem; called once at partition start. */
/** @prototypes */
void arinc_mutex_init(void);

/*
 * SET_PRIORITY for the process running as kernel thread 'thread'.
 *
 * If the process owns a mutex, only its retained priority is changed: the
 * new priority applies when the mutex is released. Otherwise this is
 * pok_thread_set_priority(). Returns the kernel's error code.
 */
int32_t arinc_mutex_set_priority(pok_thread_id_t thread,
    PRIORITY_TYPE priority);
/** @endprototypes */

#endif /* POK_NEEDS_ARINC653_MUTEX */

/*
 * Thread that holds the preemption lock (LOCK_PREEMPTION) in NORMAL mode,
 * or JET_THREAD_ID_NONE. Valid only while the lock level is positive: the
 * kernel releases the lock when that thread is stopped. Set in process.c.
 */
extern pok_thread_id_t arinc_preemption_lock_holder;

#endif /* LIBJET_ARINC_MUTEX_H */
