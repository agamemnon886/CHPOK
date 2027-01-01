/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the clock of a time limit is an
 * argument of __libc_wait(). pthread_mutex_getprioceiling() and
 * pthread_mutex_setprioceiling() are new. A signal can interrupt a thread that
 * waits: try_mutex().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_mutex_release(), which was
 * a part of pthread_mutex_unlock(): a thread also unlocks a mutex when it
 * begins to wait at a condition variable.
 */

/*
	The mutexes of libc. A mutex is an object of the application. The
	library only knows those with a priority ceiling that a thread owns:
	they are in a list of this thread, so that it always runs with the
	highest ceiling of them, in whatever order it unlocks them.

	The thread that unlocks a mutex makes the first waiting thread its
	owner. So a thread of a lower priority can't lock it in between.
*/

/*
	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * pthread_mutex_init() and the functions of libc that lock and unlock a mutex,
 * or read and change its priority ceiling.
 */

#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "pthread_internal.h"

/**
 * @funcname is_in_use
 *
 * @description
 * Tells whether threads use a mutex, so that nobody may initialize it again:
 * one owns it, and it has a priority ceiling, or some wait for it. It doesn't
 * read the object, which needn't be a mutex. Called in the critical section of
 * the threads.
 *
 * @params
 * @table
 * @row{mutex, const pthread_mutex_t *, [in] The object: only its address
 *   counts.}
 * @endtable
 *
 * @return true if they do, false if not.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The ID of a thread}
 * @row{owned, const pthread_mutex_t *, A mutex in the list of the thread}
 * @row{result, bool, The answer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01}: If a thread owns the mutex at
 *   @p mutex, and it has a priority ceiling, @p is_in_use() shall return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_032}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_02}: If a thread waits for the
 *   mutex at @p mutex, @p is_in_use() shall return true.
 *   @traced_from{SRQ_LIBC_PTHREAD_032}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}: If no thread waits for the
 *   object at @p mutex, and none owns it as a mutex with a priority ceiling,
 *   @p is_in_use() shall return false.
 *   @traced_from{SRQ_LIBC_PTHREAD_032}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01}: If @p mutex is in the list
 *   that begins with @p ceilings of an element of @p{posix_config_threads} from
 *   1 to @p{kshd.max_n_threads} minus 1 and goes on with @p{__next},
 *   @p is_in_use() shall return true.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_02}: If @p{__libc_is_waited_for()}
 *   returns true for the address of @p{__waiting} of @p mutex, @p is_in_use()
 *   shall return true.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}: If @p{__libc_is_waited_for()}
 *   returns false for this address, and @p mutex is in no such list,
 *   @p is_in_use() shall return false.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}
 *
 * @design
 * 1. Set @p result to @p{__libc_is_waited_for(&mutex->__waiting)}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}
 * 2. Set @p i to @p{1U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}
 *    1. Set @p owned to @p{posix_config_threads[i].ceilings}.
 *    2. While @p owned is not NULL and @p owned is not equal to @p mutex:
 *       1. Set @p owned to @p{owned->__next}.
 *    3. If @p owned is not NULL: @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01}
 *       1. Set @p result to true.
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_IS_IN_USE_03}
 *
 * @calls
 * - `__libc_is_waited_for()`
 */
static bool is_in_use(const pthread_mutex_t *mutex)
{
    bool result = __libc_is_waited_for(&mutex->__waiting);

    for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
        const pthread_mutex_t *owned = posix_config_threads[i].ceilings;

        while ((owned != NULL) && (owned != mutex)) {
            owned = owned->__next;
        }
        if (owned != NULL) {
            result = true;
        }
    }

    return result;
}

/**
 * @funcname give_mutex
 *
 * @description
 * Makes a thread the owner of a mutex that nobody owns, or leaves it without an
 * owner. If the mutex has a priority ceiling, the thread gets its priority at
 * once, also if it only wakes up. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @row{id, uint32_t, [in] The ID of the thread, or PTHREAD_ID_NONE for none.}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_01}: @p give_mutex() shall make
 *   the thread @p id the owner of the mutex at @p mutex, or leave the mutex
 *   without an owner if @p id is 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_037}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}: If @p id is not 0 and the
 *   mutex at @p mutex has the protocol @p{PTHREAD_PRIO_PROTECT},
 *   @p give_mutex() shall let the thread run at least with the priority ceiling
 *   of the mutex from then on.
 *   @traced_from{SRQ_LIBC_PTHREAD_039}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_03}: If the mutex at @p mutex has
 *   the protocol @p{PTHREAD_PRIO_NONE}, @p give_mutex() shall leave the
 *   priority of the thread as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_030}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_01}: @p give_mutex() shall set
 *   @p{__owner} of @p mutex to @p id.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}: If @p{__protocol} of
 *   @p mutex is @p{PTHREAD_PRIO_PROTECT} and @p id is not @p{PTHREAD_ID_NONE},
 *   @p give_mutex() shall put the mutex in front of the list @p ceilings of the
 *   element @p id of @p{posix_config_threads}, and then call
 *   @p{__libc_thread_update_priority()} once with @p id.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_03}: If @p{__protocol} of
 *   @p mutex is not @p{PTHREAD_PRIO_PROTECT} or @p id is @p{PTHREAD_ID_NONE},
 *   @p give_mutex() shall neither change a list nor call
 *   @p{__libc_thread_update_priority()}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_03}
 *
 * @design
 * 1. Set @p{mutex->__owner} to @p id.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_01}
 * 2. If @p{mutex->__protocol} is equal to @p{PTHREAD_PRIO_PROTECT} and @p id is
 *    not equal to @p{PTHREAD_ID_NONE}:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_03}
 *    1. Set @p{mutex->__next} to @p{posix_config_threads[id].ceilings}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}
 *    2. Set @p{posix_config_threads[id].ceilings} to @p mutex.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}
 *    3. Call @p{__libc_thread_update_priority()} with the argument @p id.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_GIVE_MUTEX_02}
 *
 * @calls
 * - `__libc_thread_update_priority()`
 */
static void give_mutex(pthread_mutex_t *mutex, uint32_t id)
{
    mutex->__owner = id;
    if ((mutex->__protocol == PTHREAD_PRIO_PROTECT) &&
        (id != PTHREAD_ID_NONE)) {
        mutex->__next = posix_config_threads[id].ceilings;
        posix_config_threads[id].ceilings = mutex;
        __libc_thread_update_priority(id);
    }
}

/**
 * @funcname remove_ceiling
 *
 * @description
 * Takes a mutex with a priority ceiling out of the list of the thread that owns
 * it. The priority of this thread doesn't change yet. A copy of a mutex isn't
 * in the list, which stays as it is then. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{mutex, const pthread_mutex_t *, [in] The mutex, which a thread owns.}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{link, pthread_mutex_t **, The place in the list that has the address of
 *   a mutex}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01}: @p remove_ceiling()
 *   shall let the priority ceiling of the mutex at @p mutex no longer count for
 *   the thread that owns it, and leave those of its other mutexes as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_039}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}: If the object at
 *   @p mutex is a copy of a mutex, @p remove_ceiling() shall leave the priority
 *   ceilings that count for the thread as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_039}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01}: If a place in the list
 *   @p ceilings of the element @p{__owner} of @p{posix_config_threads} has the
 *   address @p mutex, @p remove_ceiling() shall store @p{__next} of @p mutex
 *   there.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}: If no place in this list
 *   has the address @p mutex, @p remove_ceiling() shall leave the list as it
 *   is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}
 *
 * @design
 * 1. Set @p link to the address of
 *    @p{posix_config_threads[mutex->__owner].ceilings}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}
 * 2. While @p{*link} is not NULL and @p{*link} is not equal to @p mutex:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}
 *    1. Set @p link to the address of @p{(*link)->__next}.
 * 3. If @p{*link} is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_02}
 *    1. Set @p{*link} to @p{mutex->__next}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_REMOVE_CEILING_01}
 *
 * @calls
 * None.
 */
static void remove_ceiling(const pthread_mutex_t *mutex)
{
    pthread_mutex_t **link = &posix_config_threads[mutex->__owner].ceilings;

    while ((*link != NULL) && (*link != mutex)) {
        link = &(*link)->__next;
    }
    if (*link != NULL) {
        *link = mutex->__next;
    }
}

/**
 * @funcname pthread_mutex_init
 *
 * @description
 * Initializes a mutex, which no thread owns then (POSIX.1-2024). What the
 * object contained before doesn't matter: the profile has no function that ends
 * the use of a mutex, so its memory may be used again. Only a mutex that
 * threads still use is refused, if the library knows of it.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [out] The mutex.}
 * @row{attr, const pthread_mutexattr_t *, [in] Its attributes, or NULL for the
 *   default ones.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; EBUSY if threads wait
 *         for the mutex, or if one owns it, and it has a priority ceiling.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @row{used, pthread_mutexattr_t, The attributes, or the default ones}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_01}: If @p attr is NULL,
 *   and no thread uses a mutex at @p mutex (none waits for it, and none owns it
 *   if it has a priority ceiling), @p pthread_mutex_init() shall make the
 *   object at @p mutex a mutex with the protocol @p{PTHREAD_PRIO_NONE} that no
 *   thread owns, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_032}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_01,
 *     LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_02}: If @p attr are
 *   initialized attributes, and no thread uses a mutex at @p mutex (none waits
 *   for it, and none owns it if it has a priority ceiling),
 *   @p pthread_mutex_init() shall make the object at @p mutex a mutex with
 *   their protocol and their priority ceiling that no thread owns, and return
 *   0.
 *   @traced_from{SRQ_LIBC_PTHREAD_032}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_02,
 *     LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}: If @p attr is not
 *   NULL and its attributes are not initialized, @p pthread_mutex_init() shall
 *   return @p{EINVAL} without changing the object at @p mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_032, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_04}: If a thread waits
 *   for the mutex at @p mutex, or one owns it and it has a priority ceiling,
 *   @p pthread_mutex_init() shall return @p{EBUSY} without changing the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_032, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_01}: If @p attr is NULL,
 *   @p pthread_mutex_init() shall call @p pthread_mutexattr_init() once and use
 *   the attributes that it gives.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_02}: If @p attr is not
 *   NULL, @p pthread_mutex_init() shall use the attributes at @p attr.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}: If @p{__state} of
 *   the attributes is @p{PTHREAD_MUTEXATTR_VALID}, and @p is_in_use() returns
 *   false for @p mutex, @p pthread_mutex_init() shall set, in @p mutex,
 *   @p{__state} to @p{__PTHREAD_MUTEX_VALID}, @p{__owner} to
 *   @p{PTHREAD_ID_NONE}, @p{__waiting} to 0, @p{__protocol} and
 *   @p{__prioceiling} to those of the attributes and @p{__next} to NULL, in the
 *   critical section @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_04}: If @p{__state} of
 *   the attributes is not @p{PTHREAD_MUTEXATTR_VALID}, @p pthread_mutex_init()
 *   shall return @p{EINVAL} and leave @p mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_05}: If @p{__state} of
 *   the attributes is @p{PTHREAD_MUTEXATTR_VALID}, and @p is_in_use() returns
 *   true for @p mutex, @p pthread_mutex_init() shall return @p{EBUSY} and leave
 *   @p mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_04}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 * 2. If @p attr is NULL: @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_01}
 *    1. Call @p pthread_mutexattr_init() with the address of @p used, and
 *       discard the result.
 * 3. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_02}
 *    1. Set @p used to @p{*attr}.
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 * 5. If @p{used.__state} is not equal to @p{PTHREAD_MUTEXATTR_VALID}:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_04}
 *    1. Set @p result to @p{EINVAL}.
 * 6. Otherwise, if @p{is_in_use(mutex)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_05}
 *    1. Set @p result to @p{EBUSY}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 *    1. Set @p{mutex->__state} to @p{__PTHREAD_MUTEX_VALID}.
 *    2. Set @p{mutex->__owner} to @p{PTHREAD_ID_NONE}.
 *    3. Set @p{mutex->__waiting} to @p{0U}.
 *    4. Set @p{mutex->__protocol} to @p{used.__protocol}.
 *    5. Set @p{mutex->__prioceiling} to @p{used.__prioceiling}.
 *    6. Set @p{mutex->__next} to @p NULL.
 * 8. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03}
 * 9. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_INIT_05}
 *
 * @calls
 * - pthread_mutexattr_init()
 * - msection_enter()
 * - is_in_use()
 * - msection_leave()
 */
int pthread_mutex_init(pthread_mutex_t *mutex,
                       const pthread_mutexattr_t *attr)
{
    pthread_mutexattr_t used;
    int result = 0;

    if (attr == NULL) {
        (void) pthread_mutexattr_init(&used);
    } else {
        used = *attr;
    }

    msection_enter(&__libc_thread_section);
    if (used.__state != PTHREAD_MUTEXATTR_VALID) {
        result = EINVAL;
    } else if (is_in_use(mutex)) {
        result = EBUSY;
    } else {
        mutex->__state = __PTHREAD_MUTEX_VALID;
        mutex->__owner = PTHREAD_ID_NONE;
        mutex->__waiting = 0U;
        mutex->__protocol = used.__protocol;
        mutex->__prioceiling = used.__prioceiling;
        mutex->__next = NULL;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname try_mutex
 *
 * @description
 * Makes the calling thread the owner of a mutex, or lets it wait for the mutex
 * until it is the owner, a time has come or a signal interrupts it. A function
 * has handled this signal when try_mutex() returns.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @row{may_wait, bool, [in] Whether the thread waits if another one owns the
 *   mutex.}
 * @row{limit, const struct timespec *, [in] The time of CLOCK_REALTIME at which
 *   the wait ends, or NULL for none.}
 * @row{place, uint64_t *, [in,out] The place among the waiting threads, 0 at
 *   first.}
 * @endtable
 *
 * @return 0; EINVAL if the mutex isn't initialized, if it has a priority
 *         ceiling that the calling thread may not get, or if the thread would
 *         have to wait and the time limit is none; EBUSY if a thread owns the
 *         mutex and the calling one doesn't wait; EDEADLK if the calling thread
 *         owns it, or may not wait; ETIMEDOUT if the time has come; EINTR if
 *         a signal has come before.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{own, int, The own priority of the calling thread, 0 if it isn't a thread
 *   of POSIX}
 * @row{result, int, The number to return}
 * @row{self, const uint32_t, The ID of the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01}: If the mutex at @p mutex can
 *   be locked by the calling thread and no thread owns it, @p try_mutex() shall
 *   make the calling thread its owner and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_035,
 *     SRQ_LIBC_PTHREAD_036}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03,
 *     LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02}: If another thread owns the
 *   mutex and @p may_wait is true, @p try_mutex() shall wait until the mutex is
 *   given to the calling thread, and then return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_036}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07,
 *     LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03}: If the time of @p limit comes
 *   before that, @p try_mutex() shall return @p{ETIMEDOUT}, and the calling
 *   thread doesn't own the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_04}: If the object at @p mutex is
 *   not an initialized mutex, @p try_mutex() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05}: If the mutex has the protocol
 *   @p{PTHREAD_PRIO_PROTECT} and a priority ceiling that is lower than the own
 *   priority of the calling thread, @p try_mutex() shall return @p{EINVAL}
 *   without locking it.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_06}: If a thread owns the mutex,
 *   also if it is the calling one, and @p may_wait is false, @p try_mutex()
 *   shall return @p{EBUSY}.
 *   @traced_from{SRQ_LIBC_PTHREAD_035, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}: If the calling thread owns
 *   the mutex already and @p may_wait is true, @p try_mutex() shall return
 *   @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_PTHREAD_038, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}: If the calling thread would
 *   have to wait, and the nanoseconds of @p limit are less than 0 or not less
 *   than 1000000000, @p try_mutex() shall return @p{EINVAL} without waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_06}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}: If the calling thread would
 *   have to wait and may not, @p try_mutex() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_10}: If the mutex has the protocol
 *   @p{PTHREAD_PRIO_PROTECT} and the calling process is not a thread of POSIX
 *   (an ARINC 653 service has created it, or it is the error handler),
 *   @p try_mutex() shall return @p{EINVAL} without locking it.
 *   @traced_from{SRQ_LIBC_PTHREAD_042, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_11}: If a signal comes for the
 *   calling thread while it waits, @p try_mutex() shall return @p{EINTR}, and
 *   the calling thread doesn't own the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_SIGNAL_030}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01}: If @p{__state} of @p mutex is
 *   not @p{__PTHREAD_MUTEX_VALID}, @p try_mutex() shall return @p{EINVAL} and
 *   leave the mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02}: If @p mutex is initialized,
 *   its @p{__protocol} is @p{PTHREAD_PRIO_PROTECT}, and @p priority of the
 *   element of @p{posix_config_threads} for the calling thread is greater than
 *   its @p{__prioceiling}, @p try_mutex() shall return @p{EINVAL} and leave the
 *   mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03}: If @p mutex passes these
 *   checks and its @p{__owner} is @p{PTHREAD_ID_NONE}, @p try_mutex() shall
 *   call @p give_mutex() once with @p mutex and the calling thread, and return
 *   0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_04}: If @p mutex passes these
 *   checks, has an owner and @p may_wait is false, @p try_mutex() shall return
 *   @p{EBUSY} and leave the mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_06}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05}: If @p mutex passes these
 *   checks, @p may_wait is true and its @p{__owner} is the calling thread,
 *   @p try_mutex() shall return @p{EDEADLK} and leave the mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_06}: If @p mutex passes these
 *   checks, has another owner, @p may_wait is true and @p{__libc_is_limit()}
 *   returns false for @p limit, @p try_mutex() shall return @p{EINVAL} without
 *   waiting.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}: If @p mutex passes these
 *   checks, has another owner, @p may_wait is true and @p{__libc_is_limit()}
 *   returns true for @p limit, @p try_mutex() shall call @p{__libc_wait()} once
 *   with the address of its @p{__waiting}, @p{CLOCK_REALTIME}, @p limit and
 *   @p place, and return the result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02,
 *     HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09,
 *     HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_11}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}: @p try_mutex() shall do all
 *   this between one call of @p msection_enter() and one of @p msection_leave()
 *   with @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}: If @p mutex is initialized,
 *   its @p{__protocol} is @p{PTHREAD_PRIO_PROTECT}, and
 *   @p{__libc_is_priority()} returns false for this @p priority, @p try_mutex()
 *   shall return @p{EINVAL} and leave the mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_10}
 *
 * @design
 * 1. Set @p self to @p{kshd.current_thread_id}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}
 * 2. Set @p result to @p 0. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}
 * 4. Set @p own to @p{(int) posix_config_threads[self].priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}
 * 5. If @p{mutex->__state} is not equal to @p{__PTHREAD_MUTEX_VALID}:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01}
 *    1. Set @p result to @p{EINVAL}.
 * 6. Otherwise, if @p{mutex->__protocol} is equal to @p{PTHREAD_PRIO_PROTECT},
 *    and @p{__libc_is_priority(own)} is false or @p own is greater than
 *    @p{mutex->__prioceiling}: @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}
 *    1. Set @p result to @p{EINVAL}.
 * 7. Otherwise, if @p{mutex->__owner} is equal to @p{PTHREAD_ID_NONE}:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03}
 *    1. Call @p give_mutex() with the arguments @p mutex and @p self.
 * 8. Otherwise, if @p may_wait is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_04}
 *    1. Set @p result to @p{EBUSY}.
 * 9. Otherwise, if @p{mutex->__owner} is equal to @p self:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05}
 *    1. Set @p result to @p{EDEADLK}.
 * 10. Otherwise, if @p{__libc_is_limit(limit)} is false:
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_06}
 *     1. Set @p result to @p{EINVAL}.
 * 11. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07}
 *     1. Call @p{__libc_wait()} with the arguments the address of
 *        @p{mutex->__waiting}, @p{CLOCK_REALTIME}, @p limit and @p place, and
 *        store the result in @p result.
 * 12. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_08}
 * 13. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_01},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_02},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_03},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_04},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_05},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_06},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_07},
 *     @llrref{LLRQ_LIBC_PTHREAD_MUTEX_TRY_MUTEX_09}
 *
 * @calls
 * - msection_enter()
 * - `__libc_is_priority()`
 * - give_mutex()
 * - `__libc_is_limit()`
 * - `__libc_wait()`
 * - msection_leave()
 */
static int try_mutex(pthread_mutex_t *mutex, bool may_wait,
                     const struct timespec *limit, uint64_t *place)
{
    const uint32_t self = kshd.current_thread_id;
    int own;
    int result = 0;

    msection_enter(&__libc_thread_section);
    own = (int) posix_config_threads[self].priority;
    if (mutex->__state != __PTHREAD_MUTEX_VALID) {
        result = EINVAL;
    } else if ((mutex->__protocol == PTHREAD_PRIO_PROTECT) &&
               (!__libc_is_priority(own) || (own > mutex->__prioceiling))) {
        result = EINVAL;
    } else if (mutex->__owner == PTHREAD_ID_NONE) {
        give_mutex(mutex, self);
    } else if (!may_wait) {
        result = EBUSY;
    } else if (mutex->__owner == self) {
        result = EDEADLK;
    } else if (!__libc_is_limit(limit)) {
        result = EINVAL;
    } else {
        // The thread that unlocks the mutex makes this one its owner.
        result = __libc_wait(&mutex->__waiting, CLOCK_REALTIME, limit, place);
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname lock_mutex
 *
 * @description
 * Makes the calling thread the owner of a mutex: the common part of
 * pthread_mutex_lock(), pthread_mutex_trylock() and pthread_mutex_timedlock().
 *
 * If a signal interrupts the thread, it waits again after a function has
 * handled the signal, with the place that it had among the waiting threads: the
 * standard wants that for mutexes.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @row{may_wait, bool, [in] Whether the thread waits if another one owns the
 *   mutex.}
 * @row{limit, const struct timespec *, [in] The time of CLOCK_REALTIME at which
 *   the wait ends, or NULL for none.}
 * @endtable
 *
 * @return The result of try_mutex(), but never EINTR.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01}: @p lock_mutex() shall make
 *   the calling thread the owner of the mutex at @p mutex, or return an error,
 *   as @p try_mutex() does.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_035,
 *     SRQ_LIBC_PTHREAD_036}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_02}: If signals interrupt the
 *   calling thread while it waits, @p lock_mutex() shall let it wait again
 *   after they were handled, with the same place among the waiting threads.
 *   @traced_from{SRQ_LIBC_SIGNAL_030}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01,
 *     LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01}: @p lock_mutex() shall call
 *   @p try_mutex() with @p mutex, @p may_wait, @p limit and the address of a
 *   number that is 0 at first, again as long as it returns @p{EINTR}, and
 *   return its last result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_02}: @p lock_mutex() shall not
 *   change this number itself.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_02}
 *
 * @design
 * 1. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_02}
 * 2. Repeat the following while @p result is equal to @p{EINTR} (at least
 *    once): @llrref{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01}
 *    1. Call @p try_mutex() with the arguments @p mutex, @p may_wait, @p limit
 *       and the address of @p place, and store the result in @p result.
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_LOCK_MUTEX_01}
 *
 * @calls
 * - try_mutex()
 */
static int lock_mutex(pthread_mutex_t *mutex, bool may_wait,
                      const struct timespec *limit)
{
    uint64_t place = 0U;
    int result;

    // The function that handles a signal has run when try_mutex() returns.
    do {
        result = try_mutex(mutex, may_wait, limit, &place);
    } while (result == EINTR);

    return result;
}

/**
 * @funcname pthread_mutex_lock
 *
 * @description
 * Locks a mutex: makes the calling thread its owner, as soon as no other thread
 * owns it (POSIX.1-2024). If the mutex has a priority ceiling, the thread runs
 * at least with this priority until it unlocks the mutex.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @endtable
 *
 * @return 0; EINVAL if the mutex isn't initialized, or if it has a priority
 *         ceiling that is lower than the own priority of the thread, or the
 *         calling process isn't a thread of POSIX; EDEADLK if the thread owns
 *         the mutex already, or may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}: If no thread owns
 *   the mutex at @p mutex, @p pthread_mutex_lock() shall make the calling
 *   thread its owner and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_02}: If another thread
 *   owns the mutex, @p pthread_mutex_lock() shall wait until the mutex is given
 *   to the calling thread, and then return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_034}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_03}: If the object at
 *   @p mutex is not an initialized mutex, or it has a priority ceiling that is
 *   lower than the own priority of the calling thread, @p pthread_mutex_lock()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_034, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_04}: If the calling
 *   thread owns the mutex already, or would have to wait and may not,
 *   @p pthread_mutex_lock() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_PTHREAD_038, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_05}: If the mutex at
 *   @p mutex has the protocol @p{PTHREAD_PRIO_PROTECT} and the calling process
 *   is not a thread of POSIX (an ARINC 653 service has created it, or it is the
 *   error handler), @p pthread_mutex_lock() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_042, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}:
 *   @p pthread_mutex_lock() shall call @p lock_mutex() once with @p mutex, true
 *   and NULL, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_02,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_04,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_05}
 *
 * @design
 * 1. Call @p lock_mutex() with the arguments @p mutex, true and @p NULL, and
 *    return its result. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_LOCK_01}
 *
 * @calls
 * - lock_mutex()
 */
int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    return lock_mutex(mutex, true, NULL);
}

/**
 * @funcname pthread_mutex_trylock
 *
 * @description
 * Locks a mutex if no thread owns it, also not the calling one (POSIX.1-2024).
 * It never waits.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @endtable
 *
 * @return 0; EBUSY if a thread owns the mutex; EINVAL if the mutex isn't
 *         initialized, or if it has a priority ceiling that is lower than the
 *         own priority of the thread, or the calling process isn't a thread of
 *         POSIX.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}: If no thread owns
 *   the mutex at @p mutex, @p pthread_mutex_trylock() shall make the calling
 *   thread its owner and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_035}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_02}: If a thread owns
 *   the mutex, also if it is the calling one, @p pthread_mutex_trylock() shall
 *   return @p{EBUSY} without waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_035, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_03}: If the object at
 *   @p mutex is not an initialized mutex, or it has a priority ceiling that is
 *   lower than the own priority of the calling thread,
 *   @p pthread_mutex_trylock() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_035, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_04}: If the mutex at
 *   @p mutex has the protocol @p{PTHREAD_PRIO_PROTECT} and the calling process
 *   is not a thread of POSIX (an ARINC 653 service has created it, or it is the
 *   error handler), @p pthread_mutex_trylock() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_042, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}:
 *   @p pthread_mutex_trylock() shall call @p lock_mutex() once with @p mutex,
 *   false and NULL, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_02,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_04}
 *
 * @design
 * 1. Call @p lock_mutex() with the arguments @p mutex, false and @p NULL, and
 *    return its result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TRYLOCK_01}
 *
 * @calls
 * - lock_mutex()
 */
int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
    return lock_mutex(mutex, false, NULL);
}

/**
 * @funcname pthread_mutex_timedlock
 *
 * @description
 * Locks a mutex as pthread_mutex_lock(), but waits for it only until a time
 * (POSIX.1-2024). The time counts only if the thread has to wait: if no thread
 * owns the mutex, it is locked, also if the time is over or wrong.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @row{abstime, const struct timespec *, [in] The time of CLOCK_REALTIME at
 *   which the wait ends.}
 * @endtable
 *
 * @return 0; ETIMEDOUT if the time has come before the thread got the mutex;
 *         EINVAL if the mutex isn't initialized, if it has a priority ceiling
 *         that is lower than the own priority of the thread, or the calling
 *         process isn't a thread of POSIX, or if the thread would have to wait
 *         and the nanoseconds of the time are wrong; EDEADLK if the thread owns
 *         the mutex already, or may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}: If no thread
 *   owns the mutex at @p mutex, @p pthread_mutex_timedlock() shall make the
 *   calling thread its owner and return 0, whatever @p abstime is.
 *   @traced_from{SRQ_LIBC_PTHREAD_036}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_02}: If another
 *   thread owns the mutex, @p pthread_mutex_timedlock() shall wait until the
 *   mutex is given to the calling thread, and then return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_036}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_03}: If the clock
 *   @p{CLOCK_REALTIME} reaches the time @p abstime before that, or has reached
 *   it before the call, @p pthread_mutex_timedlock() shall return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_04}: If the object
 *   at @p mutex is not an initialized mutex, or it has a priority ceiling that
 *   is lower than the own priority of the calling thread,
 *   @p pthread_mutex_timedlock() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_05}: If the calling
 *   thread would have to wait, and the nanoseconds of @p abstime are less than
 *   0 or not less than 1000000000, @p pthread_mutex_timedlock() shall return
 *   @p{EINVAL} without waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_036, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_06}: If the calling
 *   thread owns the mutex already, or would have to wait and may not,
 *   @p pthread_mutex_timedlock() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_PTHREAD_038, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_07}: If the mutex at
 *   @p mutex has the protocol @p{PTHREAD_PRIO_PROTECT} and the calling process
 *   is not a thread of POSIX (an ARINC 653 service has created it, or it is the
 *   error handler), @p pthread_mutex_timedlock() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_042, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}:
 *   @p pthread_mutex_timedlock() shall call @p lock_mutex() once with @p mutex,
 *   true and @p abstime, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_02,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_04,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_05,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_06,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_07}
 *
 * @design
 * 1. Call @p lock_mutex() with the arguments @p mutex, true and @p abstime, and
 *    return its result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_TIMEDLOCK_01}
 *
 * @calls
 * - lock_mutex()
 */
int pthread_mutex_timedlock(pthread_mutex_t *mutex,
                            const struct timespec *abstime)
{
    return lock_mutex(mutex, true, abstime);
}

/**
 * @funcname __libc_mutex_release
 *
 * @description
 * Unlocks a mutex in the critical section of the threads: the common part of
 * pthread_mutex_unlock() and of the waits at a condition variable. If threads
 * wait for the mutex, the one with the highest priority is its owner from now
 * on, and of several that which has waited the longest. If the mutex has a
 * priority ceiling, the calling thread goes back to the priority that it has
 * without it, and keeps its place before the other threads of this priority.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @endtable
 *
 * @return 0; EINVAL if the mutex isn't initialized; EPERM if the calling thread
 *         doesn't own it.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @row{self, const uint32_t, The ID of the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01}: If the calling
 *   thread owns the mutex at @p mutex and no thread waits for it,
 *   @p{__libc_mutex_release()} shall leave the mutex without an owner and
 *   return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_PTHREAD_050}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03,
 *     LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02}: If the calling
 *   thread owns the mutex and threads wait for it, @p{__libc_mutex_release()}
 *   shall make the one with the highest priority its owner, and of several that
 *   which has waited the longest, let it go on, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_PTHREAD_050}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03,
 *     LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03}: If the mutex has a
 *   priority ceiling, @p{__libc_mutex_release()} shall let the calling thread
 *   run with the highest priority of its own one and of the ceilings of the
 *   mutexes that it still owns.
 *   @traced_from{SRQ_LIBC_PTHREAD_039, SRQ_LIBC_PTHREAD_040}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}: If the calling
 *   thread does not own the mutex, @p{__libc_mutex_release()} shall return
 *   @p{EPERM} without changing the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_038, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}: If the object at
 *   @p mutex is not an initialized mutex, @p{__libc_mutex_release()} shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01}: If @p{__state} of
 *   @p mutex is not @p{__PTHREAD_MUTEX_VALID}, @p{__libc_mutex_release()} shall
 *   return @p{EINVAL} and leave the mutex as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02}: If @p mutex is
 *   initialized and its @p{__owner} is not the calling thread,
 *   @p{__libc_mutex_release()} shall return @p{EPERM} and leave the mutex as it
 *   is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03}: If @p mutex is
 *   initialized and its @p{__owner} is the calling thread,
 *   @p{__libc_mutex_release()} shall call @p{__libc_wake_first()} once with the
 *   address of its @p{__waiting}, and then @p give_mutex() once with @p mutex
 *   and the result, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}: If in this case
 *   @p{__protocol} of @p mutex is @p{PTHREAD_PRIO_PROTECT},
 *   @p{__libc_mutex_release()} shall call @p remove_ceiling() once with
 *   @p mutex before that, and @p{__libc_thread_update_priority()} once with the
 *   calling thread after it.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}: If in this case
 *   @p{__protocol} of @p mutex is not @p{PTHREAD_PRIO_PROTECT},
 *   @p{__libc_mutex_release()} shall call neither @p remove_ceiling() nor
 *   @p{__libc_thread_update_priority()}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02}
 *
 * @design
 * 1. Set @p self to @p{kshd.current_thread_id}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}
 * 2. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03}
 * 3. If @p{mutex->__state} is not equal to @p{__PTHREAD_MUTEX_VALID}:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01}
 *    1. Set @p result to @p{EINVAL}.
 * 4. Otherwise, if @p{mutex->__owner} is not equal to @p self:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02}
 *    1. Set @p result to @p{EPERM}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}
 *    1. If @p{mutex->__protocol} is equal to @p{PTHREAD_PRIO_PROTECT}:
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04},
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}
 *       1. Call @p remove_ceiling() with the argument @p mutex.
 *          @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}
 *    2. Call @p give_mutex() with the arguments @p mutex and
 *       @p{__libc_wake_first(&mutex->__waiting)}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03}
 *    3. If @p{mutex->__protocol} is equal to @p{PTHREAD_PRIO_PROTECT}:
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04},
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_05}
 *       1. Call @p{__libc_thread_update_priority()} with the argument @p self.
 *          @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_04}
 * 6. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX___LIBC_MUTEX_RELEASE_03}
 *
 * @calls
 * - remove_ceiling()
 * - `__libc_wake_first()`
 * - give_mutex()
 * - `__libc_thread_update_priority()`
 */
int __libc_mutex_release(pthread_mutex_t *mutex)
{
    const uint32_t self = kshd.current_thread_id;
    int result = 0;

    if (mutex->__state != __PTHREAD_MUTEX_VALID) {
        result = EINVAL;
    } else if (mutex->__owner != self) {
        result = EPERM;
    } else {
        if (mutex->__protocol == PTHREAD_PRIO_PROTECT) {
            remove_ceiling(mutex);
        }
        give_mutex(mutex, __libc_wake_first(&mutex->__waiting));
        if (mutex->__protocol == PTHREAD_PRIO_PROTECT) {
            // Last: another thread may run at once.
            __libc_thread_update_priority(self);
        }
    }

    return result;
}

/**
 * @funcname pthread_mutex_unlock
 *
 * @description
 * Unlocks a mutex (POSIX.1-2024). If threads wait for it, the one with the
 * highest priority is its owner from now on, and of several that which has
 * waited the longest. If the mutex has a priority ceiling, the calling thread
 * goes back to the priority that it has without it, and keeps its place before
 * the other threads of this priority.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @endtable
 *
 * @return 0; EINVAL if the mutex isn't initialized; EPERM if the calling thread
 *         doesn't own it.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}: If the calling
 *   thread owns the mutex at @p mutex and no thread waits for it,
 *   @p pthread_mutex_unlock() shall leave the mutex without an owner and return
 *   0.
 *   @traced_from{SRQ_LIBC_PTHREAD_037}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_02}: If the calling
 *   thread owns the mutex and threads wait for it, @p pthread_mutex_unlock()
 *   shall make the one with the highest priority its owner, and of several that
 *   which has waited the longest, let it go on, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_037}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_03}: If the mutex has a
 *   priority ceiling, @p pthread_mutex_unlock() shall let the calling thread
 *   run with the highest priority of its own one and of the ceilings of the
 *   mutexes that it still owns.
 *   @traced_from{SRQ_LIBC_PTHREAD_039, SRQ_LIBC_PTHREAD_040}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_04}: If the calling
 *   thread does not own the mutex, @p pthread_mutex_unlock() shall return
 *   @p{EPERM} without changing the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_038, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_05}: If the object at
 *   @p mutex is not an initialized mutex, @p pthread_mutex_unlock() shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_037, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}:
 *   @p pthread_mutex_unlock() shall call @p{__libc_mutex_release()} once with
 *   @p mutex, between one call of @p msection_enter() and one of
 *   @p msection_leave() with @p{__libc_thread_section}, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_02,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_04,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_05}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * 2. Call @p{__libc_mutex_release()} with the argument @p mutex, and store the
 *    result in @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * 3. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_UNLOCK_01}
 *
 * @calls
 * - msection_enter()
 * - `__libc_mutex_release()`
 * - msection_leave()
 */
int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    int result;

    msection_enter(&__libc_thread_section);
    result = __libc_mutex_release(mutex);
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname pthread_mutex_getprioceiling
 *
 * @description
 * Gives the priority ceiling of a mutex (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{mutex, const pthread_mutex_t *, [in] The mutex.}
 * @row{prioceiling, int *, [out] The priority ceiling.}
 * @endtable
 *
 * @return 0; EINVAL if the mutex isn't initialized, or if it has no priority
 *         ceiling.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}: If the
 *   mutex at @p mutex has the protocol @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutex_getprioceiling() shall store its priority ceiling at
 *   @p prioceiling and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_044}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}: If the
 *   object at @p mutex is not an initialized mutex, or a mutex with the
 *   protocol @p{PTHREAD_PRIO_NONE}, @p pthread_mutex_getprioceiling() shall
 *   return @p{EINVAL} and store nothing.
 *   @traced_from{SRQ_LIBC_PTHREAD_044, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}: If
 *   @p{__state} of @p mutex is @p{__PTHREAD_MUTEX_VALID} and its
 *   @p{__protocol} is @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutex_getprioceiling() shall store its @p{__prioceiling} at
 *   @p prioceiling, in the critical section @p{__libc_thread_section}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}: If
 *   @p{__state} of @p mutex is not @p{__PTHREAD_MUTEX_VALID}, or its
 *   @p{__protocol} is not @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutex_getprioceiling() shall return @p{EINVAL} and store nothing
 *   at @p prioceiling.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}
 * 3. If @p{mutex->__state} is equal to @p{__PTHREAD_MUTEX_VALID} and
 *    @p{mutex->__protocol} is equal to @p{PTHREAD_PRIO_PROTECT}:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}
 *    1. Set @p{*prioceiling} to @p{mutex->__prioceiling}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}
 * 4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01}
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_GETPRIOCEILING_02}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
int pthread_mutex_getprioceiling(const pthread_mutex_t *mutex,
                                 int *prioceiling)
{
    int result = EINVAL;

    msection_enter(&__libc_thread_section);
    if ((mutex->__state == __PTHREAD_MUTEX_VALID) &&
        (mutex->__protocol == PTHREAD_PRIO_PROTECT)) {
        *prioceiling = mutex->__prioceiling;
        result = 0;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname pthread_mutex_setprioceiling
 *
 * @description
 * Changes the priority ceiling of a mutex (POSIX.1-2024). The calling thread
 * locks the mutex for that, as with pthread_mutex_lock(), and unlocks it again:
 * so nobody owns the mutex while its ceiling changes, and a thread whose own
 * priority is higher than the present ceiling can't change it.
 *
 * @params
 * @table
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex.}
 * @row{prioceiling, int, [in] The new priority ceiling.}
 * @row{old_ceiling, int *, [out] The one that the mutex had before.}
 * @endtable
 *
 * @return 0; EINVAL if the mutex isn't initialized, if it has no priority
 *         ceiling, if the new one isn't a priority of a thread, if the present
 *         one is lower than the own priority of the thread, or if the calling
 *         process isn't a thread of POSIX; EDEADLK if the thread owns the mutex
 *         already, or may not wait.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{present, int, The priority ceiling before the mutex is locked}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01}: If the
 *   mutex at @p mutex has the protocol @p{PTHREAD_PRIO_PROTECT},
 *   @p prioceiling is from 1 to 238 and the calling thread can lock the mutex,
 *   @p pthread_mutex_setprioceiling() shall wait as long as another thread owns
 *   the mutex, then make @p prioceiling its priority ceiling, store the one
 *   before at @p old_ceiling and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_044}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02,
 *     LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02}: If the
 *   object at @p mutex is not an initialized mutex, or a mutex with the
 *   protocol @p{PTHREAD_PRIO_NONE}, or if @p prioceiling is not from 1 to 238,
 *   @p pthread_mutex_setprioceiling() shall return @p{EINVAL} without changing
 *   the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_044, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}: If the
 *   priority ceiling of the mutex is lower than the own priority of the calling
 *   thread, or the calling process is not a thread of POSIX,
 *   @p pthread_mutex_setprioceiling() shall return @p{EINVAL} without changing
 *   the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_044, SRQ_LIBC_PTHREAD_042,
 *     SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02,
 *     LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}: If the
 *   calling thread owns the mutex already, @p pthread_mutex_setprioceiling()
 *   shall return @p{EDEADLK} without changing the mutex.
 *   @traced_from{SRQ_LIBC_PTHREAD_044, SRQ_LIBC_PTHREAD_038,
 *     SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02,
 *     LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01}: If
 *   @p pthread_mutex_getprioceiling() does not return 0 for @p mutex, or
 *   @p{__libc_is_priority()} returns false for @p prioceiling,
 *   @p pthread_mutex_setprioceiling() shall return @p{EINVAL} without locking
 *   the mutex.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02}: If
 *   @p pthread_mutex_getprioceiling() returns 0 for @p mutex and
 *   @p{__libc_is_priority()} true for @p prioceiling,
 *   @p pthread_mutex_setprioceiling() shall call @p lock_mutex() once with
 *   @p mutex, true and NULL.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}: If
 *   @p lock_mutex() returns 0, @p pthread_mutex_setprioceiling() shall store
 *   @p{__prioceiling} of @p mutex at @p old_ceiling and set it to
 *   @p prioceiling, both in the critical section @p{__libc_thread_section},
 *   then call @p pthread_mutex_unlock() once with @p mutex and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}: If
 *   @p lock_mutex() does not return 0, @p pthread_mutex_setprioceiling() shall
 *   return its result and leave @p mutex and @p old_ceiling as they are.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03,
 *     HLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01}
 * 2. If @p{pthread_mutex_getprioceiling(mutex, &present)} is equal to @p 0 and
 *    @p{__libc_is_priority(prioceiling)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02}
 *    1. Call @p lock_mutex() with the arguments @p mutex, true and @p NULL, and
 *       store the result in @p result.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_02}
 * 3. If @p result is equal to @p 0:
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}
 *    1. Call @p msection_enter() with the address of
 *       @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}
 *    2. Set @p{*old_ceiling} to @p{mutex->__prioceiling}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}
 *    3. Set @p{mutex->__prioceiling} to @p prioceiling.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}
 *    4. Call @p msection_leave() with the address of
 *       @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}
 *    5. Call @p pthread_mutex_unlock() with the argument @p mutex, and store
 *       the result in @p result.
 *       @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03}
 * 4. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_MUTEX_PTHREAD_MUTEX_SETPRIOCEILING_04}
 *
 * @calls
 * - pthread_mutex_getprioceiling()
 * - `__libc_is_priority()`
 * - lock_mutex()
 * - msection_enter()
 * - msection_leave()
 * - pthread_mutex_unlock()
 */
int pthread_mutex_setprioceiling(pthread_mutex_t *mutex, int prioceiling,
                                 int *old_ceiling)
{
    int present;
    int result = EINVAL;

    if ((pthread_mutex_getprioceiling(mutex, &present) == 0) &&
        __libc_is_priority(prioceiling)) {
        result = lock_mutex(mutex, true, NULL);
    }
    if (result == 0) {
        // The thread has the old ceiling until it unlocks the mutex.
        msection_enter(&__libc_thread_section);
        *old_ceiling = mutex->__prioceiling;
        mutex->__prioceiling = prioceiling;
        msection_leave(&__libc_thread_section);
        result = pthread_mutex_unlock(mutex);
    }

    return result;
}
