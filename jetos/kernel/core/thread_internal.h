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
 * Modified by Kirill Brazhnikov, 2026-11-03: thread_wait_common() adds the
 * duration with pok_time_add(), which cannot overflow.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: the function declarations are
 * hidden from Doxygen (\cond), which would otherwise document the functions a
 * second time, in the section of this header.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented); the Doxygen headers of the static
 * inline functions are plain comments (they are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: thread_move_first() and
 * thread_move_last(). thread_calendar_changed().
 */

#ifndef POK_THREAD_INTERNAL_H
#define POK_THREAD_INTERNAL_H

#include <types.h>

#include <core/thread.h>
#include <core/partition_arinc.h>
#include <core/time.h>

/* 
 * Functions for ARINC threads, used only in implementation of the
 * kernel itself.
 */

/*
 * Initialize thread structure.
 * 
 * Return TRUE on success, FALSE if failed to allocate stack.
 * 
 * Before given function, next fields should be initialized manually:
 * 
 * - name  [NAME]
 * - entry [ENTRY_POINT]
 * - base_priority [BASE_PRIORITY]
 * - period [PERIOD]
 * - time_capacity [TIME_CAPACITY]
 * - deadline [DEADLINE]
 * - user_stack_size [STACK_SIZE]
 * 
 * Should be executed with local preemption disabled.
 */
/** @prototypes */
pok_bool_t thread_create(pok_thread_t* t);


/*
 * Postpone event for given thread.
 * 
 * Called with local preemption disabled.
 */
void thread_delay_event(pok_thread_t* t, pok_time_t delay_time,
	void (*thread_delayed_func)(pok_thread_t* t));


/*
 * Cancel postponed event for given thread, if it was.
 * 
 * Called with local preemption disabled.
 */
void thread_delay_event_cancel(pok_thread_t* t);

/*
 * Set deadline for given thread.
 * 
 * Called with local preemption disabled.
 */
void thread_set_deadline(pok_thread_t* t, pok_time_t deadline_time);

/*
 * Works out again when the waits end that last until a time of the clock
 * CLOCK_REALTIME, after a partition has set it.
 *
 * Called with local preemption disabled.
 */
void thread_calendar_changed(void);

/* 
 * Mark thread as waiting on any condition except suspension.
 * 
 * Called with local preemption disabled.
 */
void thread_wait(pok_thread_t* t);


/*
 * Turn current thread to wait until specified time.
 * 
 * Should be called with local preemption disabled.
 */
void thread_wait_timed(pok_thread_t *thread, pok_time_t time);
/** @endprototypes */


/*
 * Makes a thread wait for a duration, or forever if the duration is infinite
 * (used by ports and the intra-partition communication). The duration mustn't
 * be 0. Called with local preemption disabled.
 */
static inline void thread_wait_common(pok_thread_t* t, pok_time_t duration)
{
    assert(duration != 0);

    if(pok_time_is_infinity(duration)) {
        thread_wait(t);
    }
    else {
        thread_wait_timed(t, pok_time_add(jet_system_time(), duration));
    }
}

/*
 * Awoke given thread.
 * 
 * This function can be used when:
 *   1. Thread sleeps (on `thread_delayed_event`),
 *      and sleeping time is over.
 *   2. Thread waits (on `wait_elem`), and waited object become
 *      accesible.
 *   3. Thread waits (on `wait_elem`), and timeout
 *      (on `thread_delayed_event`) is fired.
 * 
 *   4. Thread waits in INIT_* mode, and mode has been set to NORMAL.
 *      (All previouse cases related to NORMAL mode).
 * 
 * NOE: It is assumed that thread is alredy delete itself from queue
 * which is fired.
 * 
 * Called with local preemption disabled.
 * 
 * May be used as callback.
 */
/** @prototypes */
void thread_wake_up(pok_thread_t* t);

/* 
 * Suspend given thread.
 * 
 * Thread shouldn't be suspended already.
 */
void thread_suspend(pok_thread_t* t);

/* 
 * Suspend given thread for given period of time.
 * 
 * ARINC allows timed suspension only for current thread, so
 * suspended thead doesn't wait for anything else.
 * 
 * Thread shouldn't be suspended already.
 */
void thread_suspend_timed(pok_thread_t* t, pok_time_t time);

/* 
 * Resume given thread.
 * 
 * Thread should be suspended.
 */
void thread_resume(pok_thread_t* t);

/*
 * Stop given thread in NORMAL mode.
 * 
 * Called with local preemption disabled.
 * 
 * Note: For stop error handler additional actions should be taken.
 */
void thread_stop(pok_thread_t* t);

/* 
 * Whether waiting is allowed in the current context.
 * 
 * Note: Doesn't require disabled local preemption.
 * 
 * DEV: Not suitable for check waiting on msection.
 */
pok_bool_t thread_is_waiting_allowed(void);

/* 
 * Mark given thread as runnable in NORMAL mode.
 * 
 * Thread shouldn't wait on any time/resource.
 * 
 * Called with local preemption disabled.
 */
void thread_start(pok_thread_t* t);

/*
 * If thread is eligible, reorder it in the eligible queue after
 * other threads with same priority.
 * 
 * May be called after changing thread's priority.
 * 
 * Called with local preemption disabled.
 */
void thread_yield(pok_thread_t *t);

/*
 * Moves an eligible thread before the other threads of its priority.
 */
void thread_move_first(pok_thread_t* t);

/*
 * Moves an eligible thread behind the other threads of its priority. Its time
 * slice goes on: thread_yield() begins a new one.
 */
void thread_move_last(pok_thread_t* t);
/** @endprototypes */
#endif /* POK_THREAD_INTERNAL_H */
