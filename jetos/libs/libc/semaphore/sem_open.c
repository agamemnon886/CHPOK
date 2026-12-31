/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-31: the result of a function comes
 * from __libc_result(). sem_unlink() is new.
 */

/*
	The named semaphores of libc. The configuration of the partition lists
	their names (Named_Semaphores), and the build reserves the memory for
	them: posix_config_semaphores. Each partition has its own ones. A
	semaphore exists from the first sem_open() that creates it until
	sem_unlink() removes it or the partition restarts.

	There is memory for one semaphore of each name. If it is still open
	when sem_unlink() removes it, those who have it open go on using it, and
	a new one with this name can only be created when it is closed.
*/

/**
 * @file
 * sem_open(), sem_close() and sem_unlink() of libc.
 */

/*
	MISRA C:2025 Rule 17.1 deviation (this file): sem_open() takes variable
	arguments, as in the standard.
*/

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <semaphore.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "semaphore_internal.h"

/**
 * @funcname find_semaphore
 *
 * @description
 * Finds a named semaphore in the configuration of the partition. Capital and
 * small letters are different.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @return What libc keeps for the semaphore, or NULL if the configuration
 *         doesn't have the name.
 *
 * @globals
 * @table
 * @row{posix_config_semaphores, __libc_named_semaphore_t[], The named
 *   semaphores of the partition}
 * @row{posix_config_semaphores_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, __libc_named_semaphore_t *, What libc keeps for the semaphore}
 * @row{i, uint32_t, The index of a semaphore}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01}: If the configuration of the
 *   partition lists a semaphore with the name @p name, @p find_semaphore()
 *   shall return what the library keeps for it.
 *   @traced_from{SRQ_LIBC_SEM_005}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}: If the configuration of the
 *   partition lists no semaphore with the name @p name, @p find_semaphore()
 *   shall return @p{NULL}.
 *   @traced_from{SRQ_LIBC_SEM_005}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01}: If @p strcmp() returns 0 for
 *   @p name of one of the first @p{posix_config_semaphores_n} elements of
 *   @p{posix_config_semaphores} and @p name, @p find_semaphore() shall return
 *   the address of this element.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}: If @p strcmp() returns 0 for
 *   none of these elements, or if there are none, @p find_semaphore() shall
 *   return NULL.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}
 *
 * @design
 * 1. Set @p found to @p NULL. @llrref{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{posix_config_semaphores_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}
 *    1. If @p{strcmp(posix_config_semaphores[i].name, name)} is equal to @p 0:
 *       @llrref{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01}
 *       1. Set @p found to the address of @p{posix_config_semaphores[i]}.
 * 3. Return @p found. @llrref{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_FIND_SEMAPHORE_02}
 *
 * @calls
 * - strcmp()
 */
static __libc_named_semaphore_t *find_semaphore(const char *name)
{
    __libc_named_semaphore_t *found = NULL;

    for (uint32_t i = 0U; i < posix_config_semaphores_n; i++) {
        if (strcmp(posix_config_semaphores[i].name, name) == 0) {
            found = &posix_config_semaphores[i];
        }
    }

    return found;
}

/**
 * @funcname __libc_find_named
 *
 * @description
 * Finds a named semaphore by its address, for the functions that only take a
 * semaphore with a name, or only one without.
 *
 * @params
 * @table
 * @row{sem, const sem_t *, [in] The semaphore: only its address counts.}
 * @endtable
 *
 * @return What libc keeps for the semaphore, or NULL if the object isn't a
 *         named semaphore.
 *
 * @globals
 * @table
 * @row{posix_config_semaphores, __libc_named_semaphore_t[], The named
 *   semaphores of the partition}
 * @row{posix_config_semaphores_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, __libc_named_semaphore_t *, What libc keeps for the semaphore}
 * @row{i, uint32_t, The index of a semaphore}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01}: If the object at @p sem is
 *   the semaphore of a name of the configuration, @p{__libc_find_named()} shall
 *   return what the library keeps for it.
 *   @traced_from{SRQ_LIBC_SEM_008, SRQ_LIBC_SEM_015}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}: If the object at @p sem is
 *   not the semaphore of a name of the configuration, @p{__libc_find_named()}
 *   shall return @p{NULL}.
 *   @traced_from{SRQ_LIBC_SEM_008, SRQ_LIBC_SEM_015}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01}: If @p sem is the address
 *   of @p semaphore of one of the first @p{posix_config_semaphores_n} elements
 *   of @p{posix_config_semaphores}, @p{__libc_find_named()} shall return the
 *   address of this element.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01}
 * - @llrid{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}: If @p sem is no such
 *   address, or if there are no such elements, @p{__libc_find_named()} shall
 *   return NULL.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}
 *
 * @design
 * 1. Set @p found to @p NULL. @llrref{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{posix_config_semaphores_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}
 *    1. If @p sem is equal to the address of
 *       @p{posix_config_semaphores[i].semaphore}:
 *       @llrref{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01}
 *       1. Set @p found to the address of @p{posix_config_semaphores[i]}.
 * 3. Return @p found. @llrref{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN___LIBC_FIND_NAMED_02}
 *
 * @calls
 * None.
 */
__libc_named_semaphore_t *__libc_find_named(const sem_t *sem)
{
    __libc_named_semaphore_t *found = NULL;

    for (uint32_t i = 0U; i < posix_config_semaphores_n; i++) {
        if (sem == &posix_config_semaphores[i].semaphore) {
            found = &posix_config_semaphores[i];
        }
    }

    return found;
}

/**
 * @funcname sem_open
 *
 * @description
 * Opens a named semaphore, and creates it first if it doesn't exist and the
 * caller wants that (POSIX.1-2024). The names are those of the configuration of
 * the partition, which no other partition shares. Each call for a semaphore
 * that is open returns the same address.
 *
 * The third argument, the permissions, has no effect: a partition has no users.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name of the semaphore.}
 * @row{oflag, int, [in] @p{O_CREAT}: the semaphore is created if it doesn't
 *   exist. @p{O_EXCL} with it: it must not exist. Other flags have no effect.}
 * @row{..., ..., [in] With @p{O_CREAT}: the permissions, a mode_t, and the
 *   first value, an unsigned int.}
 * @endtable
 *
 * @return The semaphore; SEM_FAILED if there is an error, with its number in
 *         errno: EINVAL if the value is too large, EACCES if the semaphore
 *         can't be created because the configuration doesn't have its name,
 *         ENOENT if it doesn't exist and isn't to be created, EEXIST if it
 *         exists and must not, ENOMEM if it is to be created and the one that
 *         sem_unlink() has removed is still open.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{args, va_list, The variable arguments}
 * @row{error, int, The number of the error, or 0}
 * @row{flags, const unsigned int, The flags}
 * @row{may_create, const bool, Whether a semaphore that doesn't exist is
 *   created}
 * @row{named, __libc_named_semaphore_t *, What libc keeps for the semaphore}
 * @row{result, sem_t *, The semaphore}
 * @row{value, unsigned int, The first value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_01}: If @p oflag contains @p{O_CREAT},
 *   the value is at most 2147483647, and the configuration of the partition
 *   lists the semaphore @p name, which does not exist and is not open any more,
 *   @p sem_open() shall create it with this value, open it and return its
 *   address.
 *   @traced_from{SRQ_LIBC_SEM_004, SRQ_LIBC_SEM_005}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_02,
 *     LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03,
 *     LLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_02}: If the semaphore @p name exists,
 *   and @p oflag does not contain both @p{O_CREAT} and @p{O_EXCL}, nor
 *   @p{O_CREAT} with a value that is greater than 2147483647, @p sem_open()
 *   shall open it, leave its value as it is and return its address.
 *   @traced_from{SRQ_LIBC_SEM_004, SRQ_LIBC_SEM_009}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03,
 *     LLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}: If the semaphore @p name is open
 *   already, @p sem_open() shall return the same address as before.
 *   @traced_from{SRQ_LIBC_SEM_007}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_04}: If @p oflag contains @p{O_CREAT}
 *   and the value is greater than 2147483647, @p sem_open() shall return
 *   @p{SEM_FAILED} and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_04}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_05}: If @p oflag contains @p{O_CREAT},
 *   the value is at most 2147483647, and the configuration of the partition
 *   does not list the semaphore @p name, @p sem_open() shall return
 *   @p{SEM_FAILED} and store @p{EACCES} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_005, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}: If @p oflag does not contain
 *   @p{O_CREAT} and the semaphore @p name does not exist, @p sem_open() shall
 *   return @p{SEM_FAILED} and store @p{ENOENT} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_01, LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_07}: If @p oflag contains @p{O_CREAT}
 *   and @p{O_EXCL}, the value is at most 2147483647, and the semaphore @p name
 *   exists, @p sem_open() shall return @p{SEM_FAILED} and store @p{EEXIST} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}: If @p oflag contains @p{O_CREAT},
 *   the value is at most 2147483647, and the semaphore @p name has been removed
 *   but is still open, @p sem_open() shall return @p{SEM_FAILED} and store
 *   @p{ENOMEM} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_01}: If and only if @p oflag contains
 *   @p{O_CREAT}, @p sem_open() shall read two variable arguments, a @p{mode_t}
 *   and an @p{unsigned int}, of which the second one is the value.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_02}: If the value is not greater than
 *   @p{SEM_VALUE_MAX}, @p find_semaphore() returns an element for @p name, its
 *   @p is_created is false, its @p opened is 0 and @p oflag contains
 *   @p{O_CREAT}, @p sem_open() shall set, in this element, @p is_created to
 *   true, @p{__value} of @p semaphore to the value and its @p{__waiting} to 0.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_01}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}: If the value is not greater than
 *   @p{SEM_VALUE_MAX}, @p find_semaphore() returns an element for @p name, and
 *   either its @p is_created is false, its @p opened is 0 and @p oflag contains
 *   @p{O_CREAT}, or its @p is_created is true and @p oflag does not contain
 *   both flags, @p sem_open() shall set @p{__state} of its @p semaphore to
 *   @p{SEMAPHORE_VALID}, increment its @p opened and return the address of its
 *   @p semaphore.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_01,
 *     HLRQ_LIBC_SEM_OPEN_SEM_OPEN_02, HLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_04}: If @p oflag contains @p{O_CREAT}
 *   and the value is greater than @p{SEM_VALUE_MAX}, @p sem_open() shall store
 *   @p{EINVAL} in @p{errno} and return @p{SEM_FAILED}.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_04}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05}: If @p oflag contains @p{O_CREAT},
 *   the value is not greater than @p{SEM_VALUE_MAX}, and @p find_semaphore()
 *   returns NULL for @p name, @p sem_open() shall store @p{EACCES} in @p{errno}
 *   and return @p{SEM_FAILED}.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_05}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}: If @p oflag does not contain
 *   @p{O_CREAT}, and @p find_semaphore() returns NULL for @p name or an element
 *   whose @p is_created is false, @p sem_open() shall store @p{ENOENT} in
 *   @p{errno} and return @p{SEM_FAILED}.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07}: If @p oflag contains @p{O_CREAT}
 *   and @p{O_EXCL}, the value is not greater than @p{SEM_VALUE_MAX}, and
 *   @p find_semaphore() returns an element for @p name whose @p is_created is
 *   true, @p sem_open() shall store @p{EEXIST} in @p{errno} and return
 *   @p{SEM_FAILED}.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_07}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}: @p sem_open() shall read and change
 *   the element between one call of @p msection_enter() and one of
 *   @p msection_leave() with @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_01,
 *     HLRQ_LIBC_SEM_OPEN_SEM_OPEN_02}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}: If @p oflag contains @p{O_CREAT},
 *   the value is not greater than @p{SEM_VALUE_MAX}, and @p find_semaphore()
 *   returns an element for @p name whose @p is_created is false and whose
 *   @p opened is greater than 0, @p sem_open() shall store @p{ENOMEM} in
 *   @p{errno} and return @p{SEM_FAILED}.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) oflag}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_01}
 * 2. Set @p may_create to @p{(flags & (unsigned int) O_CREAT) != 0U}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_01}
 * 3. Set @p named to @p{find_semaphore(name)}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_02},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}
 * 4. Set @p result to @p{SEM_FAILED}. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_04},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}
 * 5. Set @p value to @p{0U}. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}
 * 6. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 * 7. If @p may_create is true: @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_01}
 *    1. Start @p args after @p oflag with @p{va_start}.
 *    2. Read the next argument, a @p{mode_t}, with @p{va_arg}, and discard it.
 *    3. Set @p value to the next argument, an @p{unsigned int}, with
 *       @p{va_arg}.
 *    4. End @p args with @p{va_end}.
 * 8. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}
 * 9. If @p value is greater than @p{(unsigned int) SEM_VALUE_MAX}:
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_04}
 *    1. Set @p error to @p{EINVAL}.
 * 10. Otherwise, if @p named is NULL and @p may_create is true:
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05}
 *     1. Set @p error to @p{EACCES}.
 * 11. Otherwise, if @p named is NULL, or @p{named->is_created} is false and
 *     @p may_create is false: @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06}
 *     1. Set @p error to @p{ENOENT}.
 * 12. Otherwise, if @p{named->is_created} is true, @p may_create is true and
 *     @p{(flags & (unsigned int) O_EXCL)} is not equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07}
 *     1. Set @p error to @p{EEXIST}.
 * 13. Otherwise, if @p{named->is_created} is false and @p{named->opened} is
 *     greater than @p{0U}: @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}
 *     1. Set @p error to @p{ENOMEM}.
 * 14. Otherwise: @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_02},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 *     1. If @p{named->is_created} is false:
 *        @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_02}
 *        1. Set @p{named->is_created} to true.
 *        2. Set @p{named->semaphore.__value} to @p value.
 *        3. Set @p{named->semaphore.__waiting} to @p{0U}.
 *     2. Set @p{named->semaphore.__state} to @p{SEMAPHORE_VALID}.
 *        @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 *     3. Increment @p{named->opened}. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 *     4. Set @p result to the address of @p{named->semaphore}.
 *        @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03}
 * 15. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_08}
 * 16. Call @p{__libc_result()} with the argument @p error, and
 *     discard the result. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_04},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}
 * 17. Return @p result. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_03},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_04},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_05},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_06},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_07},
 *     @llrref{LLRQ_LIBC_SEM_OPEN_SEM_OPEN_09}
 *
 * @calls
 * - find_semaphore()
 * - msection_enter()
 * - msection_leave()
 * - `__libc_result()`
 */
sem_t *sem_open(const char *name, int oflag, ...)
{
    const unsigned int flags = (unsigned int) oflag;
    const bool may_create = (flags & (unsigned int) O_CREAT) != 0U;
    __libc_named_semaphore_t *named = find_semaphore(name);
    sem_t *result = SEM_FAILED;
    unsigned int value = 0U;
    int error = 0;

    if (may_create) {
        va_list args;

        va_start(args, oflag);
        (void) va_arg(args, mode_t);
        value = va_arg(args, unsigned int);
        va_end(args);
    }

    msection_enter(&__libc_thread_section);
    if (value > (unsigned int) SEM_VALUE_MAX) {
        error = EINVAL;
    } else if ((named == NULL) && may_create) {
        error = EACCES;
    } else if ((named == NULL) || (!named->is_created && !may_create)) {
        error = ENOENT;
    } else if (named->is_created && may_create &&
               ((flags & (unsigned int) O_EXCL) != 0U)) {
        error = EEXIST;
    } else if (!named->is_created && (named->opened > 0U)) {
        // Its memory has the semaphore that sem_unlink() has removed.
        error = ENOMEM;
    } else {
        if (!named->is_created) {
            named->is_created = true;
            named->semaphore.__value = value;
            named->semaphore.__waiting = 0U;
        }
        named->semaphore.__state = SEMAPHORE_VALID;
        named->opened++;
        result = &named->semaphore;
    }
    msection_leave(&__libc_thread_section);
    (void) __libc_result(error);

    return result;
}

/**
 * @funcname sem_close
 *
 * @description
 * Closes a named semaphore (POSIX.1-2024). If it has been closed as often as it
 * was opened, nobody can use it any more, until it is opened again. It keeps
 * its value, unless sem_unlink() has removed it.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore, which sem_open() has returned.}
 * @endtable
 *
 * @return 0; -1 with EINVAL in errno if this isn't a named semaphore that is
 *         open.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{named, __libc_named_semaphore_t *, What libc keeps for the semaphore}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}: If the semaphore at @p sem is a
 *   named one that has been opened more often than closed, @p sem_close() shall
 *   count one use of it less and return 0.
 *   @traced_from{SRQ_LIBC_SEM_008}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_CLOSE_02}: If the semaphore at @p sem is a
 *   named one that has been opened only once more than closed, @p sem_close()
 *   shall let the other functions refuse it until it is opened again, and leave
 *   its value as it is.
 *   @traced_from{SRQ_LIBC_SEM_008, SRQ_LIBC_SEM_009}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_02}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}: If the object at @p sem is not a
 *   named semaphore, or has been closed as often as opened, @p sem_close()
 *   shall return -1, store @p{EINVAL} in @p{errno} and leave the object as it
 *   is.
 *   @traced_from{SRQ_LIBC_SEM_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}: If @p{__libc_find_named()} returns
 *   an element for @p sem, and its @p opened is greater than 0, @p sem_close()
 *   shall decrement @p opened, in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_02}: If and only if @p sem_close() has
 *   decremented @p opened to 0, it shall set @p{__state} of @p sem to 0.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_CLOSE_02}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}: If @p{__libc_find_named()} returns
 *   NULL for @p sem, or an element whose @p opened is 0, @p sem_close() shall
 *   return the result of @p{__libc_result()} for @p{EINVAL} and change nothing.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}
 *
 * @design
 * 1. Set @p named to @p{__libc_find_named(sem)}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}
 * 4. If @p named is NULL or @p{named->opened} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}
 *    1. Set @p error to @p{EINVAL}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_02}
 *    1. Decrement @p{named->opened}. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}
 *    2. If @p{named->opened} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_02}
 *       1. Set @p{sem->__state} to @p{0U}.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01}
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_CLOSE_03}
 *
 * @calls
 * - `__libc_find_named()`
 * - msection_enter()
 * - msection_leave()
 * - `__libc_result()`
 */
int sem_close(sem_t *sem)
{
    __libc_named_semaphore_t *named = __libc_find_named(sem);
    int error = 0;

    msection_enter(&__libc_thread_section);
    if ((named == NULL) || (named->opened == 0U)) {
        error = EINVAL;
    } else {
        named->opened--;
        if (named->opened == 0U) {
            sem->__state = 0U;
        }
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname sem_unlink
 *
 * @description
 * Removes a named semaphore (POSIX.1-2024). Those who have it open can go on
 * using it until they close it. sem_open() can create a new one with this name
 * then: there is memory for one semaphore of each name.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name of the semaphore.}
 * @endtable
 *
 * @return 0; -1 with ENOENT in errno if the semaphore doesn't exist, also if
 *         the configuration doesn't have its name.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{named, __libc_named_semaphore_t *, What libc keeps for the semaphore}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}: If the semaphore @p name exists,
 *   @p sem_unlink() shall remove it, so that @p sem_open() does not find it any
 *   more, and return 0.
 *   @traced_from{SRQ_LIBC_SEM_016}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}: If the semaphore @p name is open,
 *   @p sem_unlink() shall leave its value and the threads that wait for it as
 *   they are.
 *   @traced_from{SRQ_LIBC_SEM_018}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}
 * - @hlrid{HLRQ_LIBC_SEM_OPEN_SEM_UNLINK_03}: If the semaphore @p name does not
 *   exist, @p sem_unlink() shall return -1 and store @p{ENOENT} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}: If @p find_semaphore() returns an
 *   element for @p name, and its @p is_created is true, @p sem_unlink() shall
 *   set @p is_created to false and change nothing else, in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01,
 *     HLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}
 * - @llrid{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}: If @p find_semaphore() returns
 *   NULL for @p name, or an element whose @p is_created is false,
 *   @p sem_unlink() shall return the result of @p{__libc_result()} for
 *   @p{ENOENT} and change nothing.
 *   @traced_from{HLRQ_LIBC_SEM_OPEN_SEM_UNLINK_03}
 *
 * @design
 * 1. Set @p named to @p{find_semaphore(name)}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}
 * 4. If @p named is NULL or @p{named->is_created} is false:
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}
 *    1. Set @p error to @p{ENOENT}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}
 *    1. Set @p{named->is_created} to false.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01}
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_01},
 *    @llrref{LLRQ_LIBC_SEM_OPEN_SEM_UNLINK_02}
 *
 * @calls
 * - find_semaphore()
 * - msection_enter()
 * - msection_leave()
 * - `__libc_result()`
 */
int sem_unlink(const char *name)
{
    __libc_named_semaphore_t *named = find_semaphore(name);
    int error = 0;

    msection_enter(&__libc_thread_section);
    if ((named == NULL) || !named->is_created) {
        error = ENOENT;
    } else {
        named->is_created = false;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
