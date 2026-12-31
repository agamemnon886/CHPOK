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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; if-else-if
 * chains end with else; msection_wq_size() returns 0 if the syscall fails
 * instead of an uninitialized value.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: increments and
 * assignments are separate statements; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_thread_shared_data_t, msection_t, msection_wq_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The file is moved from libpok/core/ to libpok/libcore/.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: msection_wq_del() leaves the queue
 * as it is if the kernel has already removed the thread. Before, it emptied the
 * queue then, and the threads that still waited in it were never woken.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: msection_leave() lets the kernel
 * interrupt a thread for which a signal has come meanwhile.
 */

/**
 * @file
 * msections: the critical sections of the partition's processes, entered
 * without a syscall when they are free, and their wait queues (in the
 * data shared with the kernel).
 */

#include <msection.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>

#include <arinc653/types.h>
#include <utils.h>

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): the shared data of a thread
 * is found by adding its ID to the start of the array of all threads.
 */

/**
 * @funcname msection_init
 *
 * @description
 * Initializes an msection: free.
 *
 * @params
 * @table
 * @row{section, msection_t *, [out] The section.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{section->owner} to @p{JET_THREAD_ID_NONE}.
 * 2. Set @p{section->msection_kernel_flags} to @p 0.
 *
 * @calls
 * None.
 */
void msection_init(msection_t* section)
{
    section->owner = JET_THREAD_ID_NONE;
    section->msection_kernel_flags = 0;
}

/**
 * @funcname msection_enter
 *
 * @description
 * Enters an msection: takes it if it is free, else waits for it (a syscall). On
 * error (incorrect state, incorrect parameter) the partition is terminated (but
 * can be restarted).
 *
 * @params
 * @table
 * @row{section, msection_t *, [in,out] The section.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{tshd_current, jet_thread_shared_data_t *, The current thread's shared
 *   data}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p tshd_current to @p{kshd.tshd + kshd.current_thread_id}.
 * 2. Increment @p{tshd_current->msection_count}.
 * 3. Set @p{tshd_current->msection_entering} to @p section.
 * 4. If @p{section->owner} is equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p{section->owner} to @p kshd.current_thread_id.
 * 5. Otherwise, if @p{section->owner} is not equal to
 *    @p{kshd.current_thread_id}:
 *    1. Call @p jet_msection_enter_helper() with the argument @p section.
 * 6. Otherwise:
 *    1. Do nothing.
 * 7. Set @p{tshd_current->msection_entering} to @p NULL.
 *
 * @calls
 * - jet_msection_enter_helper()
 */
void msection_enter(msection_t* section)
{
    jet_thread_shared_data_t* tshd_current = kshd.tshd + kshd.current_thread_id;

    tshd_current->msection_count++;
    tshd_current->msection_entering = section;

    if(section->owner == JET_THREAD_ID_NONE)
    {
        section->owner = kshd.current_thread_id;
    }
    else if(section->owner != kshd.current_thread_id)
    {
        (void) jet_msection_enter_helper(section); //syscall
    }
    else
    {
        // The section is already ours.
    }

    tshd_current->msection_entering = NULL;
}

/**
 * @funcname msection_leave
 *
 * @description
 * Leaves an msection; reschedules if the thread has been killed meanwhile (it
 * is killed now), if a signal has come for it (the kernel interrupts it now) or
 * if someone waits on the section. On error the partition is terminated (but can
 * be restarted).
 *
 * @params
 * @table
 * @row{section, msection_t *, [in,out] The section.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{tshd_current, jet_thread_shared_data_t *, The current thread's shared
 *   data}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p tshd_current to @p{kshd.tshd + kshd.current_thread_id}.
 * 2. Set @p{section->owner} to @p{JET_THREAD_ID_NONE}.
 * 3. Decrement @p{tshd_current->msection_count}.
 * 4. If @p{tshd_current->msection_count} is equal to @p{0U}, and
 *    @p{(tshd_current->thread_kernel_flags & THREAD_KERNEL_FLAG_KILLED)} is not
 *    equal to @p{0U} or @p{tshd_current->signal_request} is not equal to
 *    @p{0U}:
 *    1. Call @p jet_resched().
 * 5. Otherwise, if @p{(section->msection_kernel_flags &}
 *    @p{MSECTION_KERNEL_FLAG_RESCHED_AFTER_LEAVE)} is not equal to @p{0U}:
 *    1. Call @p jet_resched().
 * 6. Otherwise:
 *    1. Do nothing.
 *
 * @calls
 * - jet_resched()
 */
void msection_leave(msection_t* section)
{
    jet_thread_shared_data_t* tshd_current = kshd.tshd + kshd.current_thread_id;
    // TODO: assert(tshd_current->msection_count > 0);

    section->owner = JET_THREAD_ID_NONE;
    tshd_current->msection_count--;

    if((tshd_current->msection_count == 0U)
        && (((tshd_current->thread_kernel_flags & THREAD_KERNEL_FLAG_KILLED)
             != 0U)
            || (tshd_current->signal_request != 0U)))
    {
        // Let us being killed, or interrupted by a signal.
        (void) jet_resched();
    }
    else if((section->msection_kernel_flags
             & MSECTION_KERNEL_FLAG_RESCHED_AFTER_LEAVE) != 0U)
    {
        // Someone waits on the section.
        (void) jet_resched();
    }
    else
    {
        // Nobody waits: no reschedule is needed.
    }
}

/**
 * @funcname msection_wait
 *
 * @description
 * Atomically leaves an msection and waits (a syscall), up to a time-out if it
 * isn't negative. The section should be the only one which the process enters;
 * after being awoken (whatever the reason), the process enters the section
 * again.
 *
 * @params
 * @table
 * @row{section, msection_t *, [in,out] The section.}
 * @row{timeout, pok_time_t, [in] The time-out.}
 * @endtable
 *
 * @return EOK (awoken by msection_notify()), ETIMEDOUT,
 *         ECANCELED (someone calls STOP() for it) or EDEADLK
 *         (waiting isn't allowed in this mode).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p jet_msection_wait() with the arguments @p section and the address
 *    of @p timeout, and return its result.
 *
 * @calls
 * - jet_msection_wait()
 */
int32_t msection_wait(msection_t* section, pok_time_t timeout)
{
    return jet_msection_wait(section, &timeout);
}

/**
 * @funcname msection_notify
 *
 * @description
 * Awakes a thread which waits on an msection (a syscall). The current thread
 * should have entered the section, so the awoken thread may continue only after
 * it leaves the section.
 *
 * @params
 * @table
 * @row{section, msection_t *, [in] The section.}
 * @row{thread_id, pok_thread_id_t, [in] The thread.}
 * @endtable
 *
 * @return EOK (it has been awoken), ESRCH (it doesn't wait)
 *         or EINVAL (thread_id is invalid).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p jet_msection_notify() with the arguments @p section and
 *    @p thread_id, and return its result.
 *
 * @calls
 * - jet_msection_notify()
 */
int32_t msection_notify(msection_t* section, pok_thread_id_t thread_id)
{
    return jet_msection_notify(section, thread_id);
}

/**
 * @funcname msection_wq_add
 *
 * @description
 * Adds the current thread to an msection wait queue: before a thread, or at the
 * end of the queue.
 *
 * @params
 * @table
 * @row{wq, msection_wq_t *, [in] The wait queue.}
 * @row{next, pok_thread_id_t, [in] The thread to add before, or
 *   JET_THREAD_ID_NONE for the end.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{pnext, pok_thread_id_t *, The link of the next thread (or the last one
 *   of the queue)}
 * @row{pprev, pok_thread_id_t *, The link of the thread before (or the first
 *   one of the queue)}
 * @row{prev, pok_thread_id_t, The thread before}
 * @row{tshd_current, jet_thread_shared_data_t *, The current thread's shared
 *   data}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{next} is not equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p pnext to the address of @p{kshd.tshd[next].wq_prev}.
 * 2. Otherwise:
 *    1. Set @p pnext to the address of @p{wq->last}.
 * 3. Set @p{prev} to the value at @p pnext.
 * 4. If @p{prev} is not equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p pprev to the address of @p{kshd.tshd[prev].wq_next}.
 * 5. Otherwise:
 *    1. Set @p pprev to the address of @p{wq->first}.
 * 6. Set @p tshd_current to the address of
 *    @p{kshd.tshd[kshd.current_thread_id]}.
 * 7. Set @p{tshd_current->wq_next} to @p{next}.
 * 8. Set @p{tshd_current->wq_prev} to @p{prev}.
 * 9. Set @p{*pprev} to @p kshd.current_thread_id.
 * 10. Set @p{*pnext} to @p kshd.current_thread_id.
 *
 * @calls
 * None.
 */
void msection_wq_add(msection_wq_t* wq, pok_thread_id_t next)
{
    pok_thread_id_t *pnext;

    if (next != JET_THREAD_ID_NONE) {
        pnext = &kshd.tshd[next].wq_prev;
    } else {
        pnext = &wq->last;
    }

    pok_thread_id_t prev = *pnext;

    pok_thread_id_t* pprev;

    if (prev != JET_THREAD_ID_NONE) {
        pprev = &kshd.tshd[prev].wq_next;
    } else {
        pprev = &wq->first;
    }

    jet_thread_shared_data_t* tshd_current = &kshd.tshd[kshd.current_thread_id];

    tshd_current->wq_next = next;
    tshd_current->wq_prev = prev;

    *pprev = kshd.current_thread_id;
    *pnext = kshd.current_thread_id;
}

/**
 * @funcname msection_wq_add_after
 *
 * @description
 * Adds the current thread to an msection wait queue: after a thread, or at the
 * beginning of the queue.
 *
 * @params
 * @table
 * @row{wq, msection_wq_t *, [in] The wait queue.}
 * @row{prev, pok_thread_id_t, [in] The thread to add after, or
 *   JET_THREAD_ID_NONE for the beginning.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{next, pok_thread_id_t, The thread after}
 * @row{pnext, pok_thread_id_t *, The link of the next thread (or the last one
 *   of the queue)}
 * @row{pprev, pok_thread_id_t *, The link of the thread before (or the first
 *   one of the queue)}
 * @row{tshd_current, jet_thread_shared_data_t *, The current thread's shared
 *   data}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{prev} is not equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p pprev to the address of @p{kshd.tshd[prev].wq_next}.
 * 2. Otherwise:
 *    1. Set @p pprev to the address of @p{wq->first}.
 * 3. Set @p{next} to the value at @p pprev.
 * 4. If @p{next} is not equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p pnext to the address of @p{kshd.tshd[next].wq_prev}.
 * 5. Otherwise:
 *    1. Set @p pnext to the address of @p{wq->last}.
 * 6. Set @p tshd_current to the address of
 *    @p{kshd.tshd[kshd.current_thread_id]}.
 * 7. Set @p{tshd_current->wq_next} to @p{next}.
 * 8. Set @p{tshd_current->wq_prev} to @p{prev}.
 * 9. Set @p{*pprev} to @p kshd.current_thread_id.
 * 10. Set @p{*pnext} to @p kshd.current_thread_id.
 *
 * @calls
 * None.
 */
void msection_wq_add_after(msection_wq_t* wq, pok_thread_id_t prev)
{
    pok_thread_id_t* pprev;

    if (prev != JET_THREAD_ID_NONE) {
        pprev = &kshd.tshd[prev].wq_next;
    } else {
        pprev = &wq->first;
    }

    pok_thread_id_t next = *pprev;

    pok_thread_id_t *pnext;

    if (next != JET_THREAD_ID_NONE) {
        pnext = &kshd.tshd[next].wq_prev;
    } else {
        pnext = &wq->last;
    }

    jet_thread_shared_data_t* tshd_current = &kshd.tshd[kshd.current_thread_id];

    tshd_current->wq_next = next;
    tshd_current->wq_prev = prev;

    *pprev = kshd.current_thread_id;
    *pnext = kshd.current_thread_id;
}

/**
 * @funcname msection_wq_del
 *
 * @description
 * Removes a thread from an msection wait queue, if it is in the queue. A thread
 * whose wait has ended by a time-out or a stop removes itself with it; the
 * kernel may have done so before, as it removes the threads that no longer
 * wait when it counts or wakes those of the queue.
 *
 * @params
 * @table
 * @row{wq, msection_wq_t *, [in,out] The wait queue.}
 * @row{thread, pok_thread_id_t, [in] The thread.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * @table
 * @row{next, pok_thread_id_t, The thread after}
 * @row{pnext, pok_thread_id_t *, The link of the next thread (or the last one
 *   of the queue)}
 * @row{pprev, pok_thread_id_t *, The link of the thread before (or the first
 *   one of the queue)}
 * @row{prev, pok_thread_id_t, The thread before}
 * @row{tshd_t, jet_thread_shared_data_t *, The thread's shared data}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p tshd_t to the address of @p{kshd.tshd[thread]}.
 * 2. Set @p{next} to @p{tshd_t->wq_next}.
 * 3. Set @p{prev} to @p{tshd_t->wq_prev}.
 * 4. If @p{prev} is equal to @p{JET_THREAD_ID_NONE} and @p{wq->first} is not
 *    equal to @p{thread}:
 *    1. Return.
 * 5. If @p{next} is not equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p pnext to the address of @p{kshd.tshd[next].wq_prev}.
 * 6. Otherwise:
 *    1. Set @p pnext to the address of @p{wq->last}.
 * 7. If @p{prev} is not equal to @p{JET_THREAD_ID_NONE}:
 *    1. Set @p pprev to the address of @p{kshd.tshd[prev].wq_next}.
 * 8. Otherwise:
 *    1. Set @p pprev to the address of @p{wq->first}.
 * 9. Set @p{*pnext} to @p{prev}.
 * 10. Set @p{*pprev} to @p{next}.
 * 11. Set @p{tshd_t->wq_prev} to @p{JET_THREAD_ID_NONE}.
 * 12. Set @p{tshd_t->wq_next} to @p{JET_THREAD_ID_NONE}.
 *
 * @calls
 * None.
 */
void msection_wq_del(msection_wq_t* wq, pok_thread_id_t thread)
{
    jet_thread_shared_data_t* tshd_t = &kshd.tshd[thread];

    pok_thread_id_t next = tshd_t->wq_next;
    pok_thread_id_t prev = tshd_t->wq_prev;

    /*
     * Only the first thread of the queue has none before it: this one isn't
     * in the queue any more, the kernel has removed it.
     */
    if ((prev == JET_THREAD_ID_NONE) && (wq->first != thread)) {
        return;
    }

    pok_thread_id_t *pnext;

    if (next != JET_THREAD_ID_NONE) {
        pnext = &kshd.tshd[next].wq_prev;
    } else {
        pnext = &wq->last;
    }

    pok_thread_id_t *pprev;

    if (prev != JET_THREAD_ID_NONE) {
        pprev = &kshd.tshd[prev].wq_next;
    } else {
        pprev = &wq->first;
    }

    *pnext = prev;
    *pprev = next;

    tshd_t->wq_prev = JET_THREAD_ID_NONE;
    tshd_t->wq_next = JET_THREAD_ID_NONE;
}


/**
 * @funcname msection_wq_notify
 *
 * @description
 * Awakes waiting threads of a wait queue (a syscall); every thread in the queue
 * which hasn't waited is removed from it. With is_all, all waiting threads (the
 * list of the awoken threads may be iterated from user space); otherwise only
 * the first, then pointed by wq->first. Called only by the owner of the
 * section.
 *
 * @params
 * @table
 * @row{section, msection_t *, [in] The section.}
 * @row{wq, msection_wq_t *, [in,out] The wait queue.}
 * @row{is_all, pok_bool_t, [in] Whether to awake all.}
 * @endtable
 *
 * @return EOK (at least one thread has been notified) or
 *         ESRCH (no thread waits).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p jet_msection_wq_notify() with the arguments @p section, @p wq and
 *    @p is_all, and return its result.
 *
 * @calls
 * - jet_msection_wq_notify()
 */
int32_t msection_wq_notify(msection_t* section,
    msection_wq_t* wq,
    pok_bool_t is_all)
{
    return jet_msection_wq_notify(section, wq, is_all);
}

/**
 * @funcname msection_wq_size
 *
 * @description
 * Returns the number of waiting threads of a wait queue (a syscall); every
 * thread in the queue which hasn't waited is removed from it.
 *
 * @params
 * @table
 * @row{section, msection_t *, [in] The section.}
 * @row{wq, msection_wq_t *, [in,out] The wait queue.}
 * @endtable
 *
 * @return The number (0 on an error).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, size_t, The number}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{jet_msection_wq_size(section, wq, &size)} is not equal to
 *    @p{EOK}:
 *    1. Set @p size to @p 0.
 * 2. Return @p size.
 *
 * @calls
 * - jet_msection_wq_size()
 */
size_t msection_wq_size(msection_t* section,
   msection_wq_t* wq)
{
    size_t size;

    if(jet_msection_wq_size(section, wq, &size) != EOK) {
        size = 0;
    }

    return size;
}
