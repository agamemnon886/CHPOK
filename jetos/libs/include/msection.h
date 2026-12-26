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
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: increments and
 * assignments are separate statements.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: the function declarations are
 * hidden from Doxygen (\cond), which would otherwise document the functions a
 * second time, in the section of this header.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: msection_t, msection_wq_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t); the Doxygen comment of the file is removed (header
 * files are not documented); the Doxygen headers of the static inline functions
 * are plain comments (they are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the comment of msection_wq_del()
 * says what it does for a thread that isn't in the queue any more.
 */

#ifndef LIBJET_MSECTION_H
#define LIBJET_MSECTION_H

#include <uapi/msection.h>

/* Initialize mscection object. */
/** @prototypes */
void msection_init(msection_t* section);

/* 
 * Enter into given msection.
 * 
 * On error (incorrect state, incorrect parameter) partition is terminated
 * (but can be restarted).
 */
void msection_enter(msection_t* section);

/*
 * Leave given msection.
 * 
 * On error (incorrect state, incorrect parameter) partition is terminated
 * (but can be restarted).
 */
void msection_leave(msection_t* section);

/*
 * Atomically leave msection and wait.
 * 
 * If timeout is non-negative, waiting will be automatically stopped since given interval.
 * 
 * The section should the only one which the process enters.
 * After being awoken (whatever reason), the process enters to given section again.
 * 
 * Returns:
 * 
 *     EOK: Process has been awoken by msection_notify().
 *     ETIMEDOUT: Process has been awoken by timeout.
 *     ECANCELED: Someone calls STOP() for us.
 * 
 *     EDEADLK: Waiting is not allowed in given mode.
 */
int32_t msection_wait(msection_t* section, pok_time_t timeout);


/*
 * Awoke thread which waits on given section.
 * 
 * Current thread should have given section entered.
 * So, awoken thread may continue only after given thread leaves the section.
 * 
 * Returns:
 * 
 *     EOK: Thread had wait on the section and we have awoken it.
 *     ESRCH: Thread is not waited.
 * 
 *     EINVAL: thread_id is invalid.
 */
int32_t msection_notify(msection_t* section, pok_thread_id_t thread_id);
/** @endprototypes */


/*
 * Initializes a wait queue: empty.
 */
static inline void msection_wq_init(msection_wq_t* wq)
{
    wq->last = JET_THREAD_ID_NONE;
    wq->first = JET_THREAD_ID_NONE;
}

/* 
 * Add current thread into the msection wait queue.
 * 
 * If 'next' is not JET_THREAD_ID_NONE, add before given thread.
 * Otherwise add to the end of the queue.
 */
/** @prototypes */
void msection_wq_add(msection_wq_t* wq, pok_thread_id_t next);

/* 
 * Add current thread into the msection wait queue.
 * 
 * If 'prev' is not JET_THREAD_ID_NONE, add after given thread.
 * Otherwise add to the beginning of the queue.
 */
void msection_wq_add_after(msection_wq_t* wq, pok_thread_id_t prev);


/*
 * Remove thread from the msection wait queue, if it is in the queue.
 *
 * A thread whose wait has ended by a time-out or a stop removes itself. The
 * kernel may have removed it before (see the two functions below): then the
 * queue stays as it is.
 */
void msection_wq_del(msection_wq_t* wq, pok_thread_id_t thread);


/* 
 * Awoke waiting threads in the waitqueue.
 * 
 * Every thread in the queue which hasn't waited at the function's call
 * is removed from the queue.
 * 
 * If 'is_all' is TRUE, notify all waiting threads. List of the
 * awoken threads may be iterated directly from user space.
 * If 'is_all' is FALSE, the first waiting thread only. This thread
 * will be pointed by wq->first after the call.
 * 
 * May be called only by the owner of the section.
 * 
 * Returns:
 * 
 *     EOK - at least on thread has been notified.
 *     ESRCH - there is no waiting threads in the waitqueue.
 */
int32_t msection_wq_notify(msection_t* section,
    msection_wq_t* wq,
    pok_bool_t is_all);

/*
 * Return number of waiting threads in the waitqueue.
 * 
 * Every thread in the queue which hasn't waited at the function's call
 * is removed from the queue.
 */
size_t msection_wq_size(msection_t* section,
   msection_wq_t* wq);
/** @endprototypes */

#endif /* LIBJET_MSECTION_H */
