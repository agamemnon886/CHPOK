/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 */

/*
	The values that each thread has for itself. All threads know a value by
	the same key, and each one has its own.

	The configuration of the partition says how many keys there can be. So
	the memory for the values of all threads is there from the start: NULL
	for each thread and each key. The profile has no function that removes a
	key.

	A thread reads and writes only its own values, and a key doesn't change
	any more as soon as somebody has it. So only pthread_key_create() needs
	a critical section.
*/

/**
 * @file
 * pthread_key_create(), pthread_getspecific() and pthread_setspecific() of
 * libc, and the end of the values of a thread.
 */

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "pthread_internal.h"

// How many keys there are: their numbers are from 1 to this one.
static uint32_t keys_created;

/**
 * @funcname own_values
 *
 * @description
 * Finds the values of the calling thread: one for each key that there can be.
 *
 * @return The address of the first one.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_keys_n, const uint32_t, How many keys there can be}
 * @row{posix_config_values, void *[], The values of all threads}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_OWN_VALUES_01}: @p own_values() shall return
 *   the address of the values that only the calling thread has.
 *   @traced_from{SRQ_LIBC_PTHREAD_058}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_OWN_VALUES_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_OWN_VALUES_01}: @p own_values() shall return
 *   the address of the element of @p{posix_config_values} whose index is
 *   @p{kshd.current_thread_id} times @p{posix_config_keys_n}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_OWN_VALUES_01}
 *
 * @design
 * 1. Return the address of
 *    @p{posix_config_values[kshd.current_thread_id * posix_config_keys_n]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_OWN_VALUES_01}
 *
 * @calls
 * None.
 */
static void **own_values(void)
{
    return &posix_config_values[kshd.current_thread_id * posix_config_keys_n];
}

/**
 * @funcname is_key
 *
 * @description
 * Tells whether a number is a key that pthread_key_create() has given.
 *
 * @params
 * @table
 * @row{key, pthread_key_t, [in] The number.}
 * @endtable
 *
 * @return true if it is, false if not.
 *
 * @globals
 * @table
 * @row{keys_created, static uint32_t, How many keys there are}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_IS_KEY_01}: If @p key is one of the keys that
 *   @p pthread_key_create() has given, @p is_key() shall return @p{true}.
 *   @traced_from{SRQ_LIBC_PTHREAD_058}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_IS_KEY_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_IS_KEY_02}: If @p key is none of them, as 0
 *   always is, @p is_key() shall return @p{false}.
 *   @traced_from{SRQ_LIBC_PTHREAD_058, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_IS_KEY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_IS_KEY_01}: If @p key is greater than 0 and
 *   less than or equal to @p{keys_created}, @p is_key() shall return true.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_IS_KEY_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_IS_KEY_02}: If @p key is 0 or greater than
 *   @p{keys_created}, @p is_key() shall return false.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_IS_KEY_02}
 *
 * @design
 * 1. Return whether @p key is greater than @p{0U} and less than or equal to
 *    @p{keys_created}. @llrref{LLRQ_LIBC_PTHREAD_KEY_IS_KEY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_IS_KEY_02}
 *
 * @calls
 * None.
 */
static bool is_key(pthread_key_t key)
{
    return (key > 0U) && (key <= keys_created);
}

/**
 * @funcname pthread_key_create
 *
 * @description
 * Creates a key for which each thread has a value of its own, NULL at first
 * (POSIX.1-2024). When a thread ends and its value isn't NULL, the destructor
 * gets this value, for example to free its memory.
 *
 * @params
 * @table
 * @row{key, pthread_key_t *, [out] The key.}
 * @row{destructor, void (*)(void *), [in] The destructor, or NULL for none.}
 * @endtable
 *
 * @return 0; EAGAIN if the partition has as many keys as its configuration
 *         allows.
 *
 * @globals
 * @table
 * @row{keys_created, static uint32_t, How many keys there are}
 * @row{posix_config_destructors, __libc_destructor_fn_t[], The destructors of
 *   the keys}
 * @row{posix_config_keys_n, const uint32_t, How many keys there can be}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}: If the partition has
 *   fewer keys than its configuration allows, @p pthread_key_create() shall
 *   create a new one, for which every thread has the value NULL, with the
 *   destructor @p destructor, store it at @p key and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_057, SRQ_LIBC_PTHREAD_060}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01,
 *     LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}: If the partition has
 *   as many keys as its configuration allows, @p pthread_key_create() shall
 *   return @p{EAGAIN} without storing anything.
 *   @traced_from{SRQ_LIBC_PTHREAD_060, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}: If
 *   @p{keys_created} is less than @p{posix_config_keys_n},
 *   @p pthread_key_create() shall set the element of
 *   @p{posix_config_destructors} with the index @p{keys_created} to
 *   @p destructor, then increment @p{keys_created}, store it at @p key and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}: If
 *   @p{keys_created} is not less than @p{posix_config_keys_n},
 *   @p pthread_key_create() shall return @p{EAGAIN} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_03}:
 *   @p pthread_key_create() shall do all this between one call of
 *   @p msection_enter() and one of @p msection_leave() with
 *   @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}
 *
 * @design
 * 1. Set @p result to @p{EAGAIN}.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_03}
 * 3. If @p{keys_created} is less than @p{posix_config_keys_n}:
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}
 *    1. Set @p{posix_config_destructors[keys_created]} to @p destructor.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}
 *    2. Increment @p{keys_created}.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}
 *    3. Set @p{*key} to @p{keys_created}.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}
 *    4. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01}
 * 4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_03}
 * 5. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_KEY_CREATE_02}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
int pthread_key_create(pthread_key_t *key, void (*destructor)(void *value))
{
    int result = EAGAIN;

    msection_enter(&__libc_thread_section);
    if (keys_created < posix_config_keys_n) {
        posix_config_destructors[keys_created] = destructor;
        keys_created++;
        *key = keys_created;
        result = 0;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname pthread_getspecific
 *
 * @description
 * Gives the value that the calling thread has for a key (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{key, pthread_key_t, [in] The key.}
 * @endtable
 *
 * @return The value; NULL if the thread has set none, or if it is no key.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, void *, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01}: If @p key is a key,
 *   @p pthread_getspecific() shall return the value that the calling thread has
 *   set for it last, or NULL if it has set none.
 *   @traced_from{SRQ_LIBC_PTHREAD_058}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}: If @p key is no key,
 *   @p pthread_getspecific() shall return NULL.
 *   @traced_from{SRQ_LIBC_PTHREAD_058}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01}: If @p is_key()
 *   returns true for @p key, @p pthread_getspecific() shall return the element
 *   with the index @p key minus 1 of the values at the address that
 *   @p own_values() returns.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}: If @p is_key()
 *   returns false for @p key, @p pthread_getspecific() shall return NULL.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}
 *
 * @design
 * 1. Set @p result to NULL.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}
 * 2. If @p{is_key(key)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}
 *    1. Set @p result to @p{own_values()[key - 1U]}.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_GETSPECIFIC_02}
 *
 * @calls
 * - is_key()
 * - own_values()
 */
void *pthread_getspecific(pthread_key_t key)
{
    void *result = NULL;

    if (is_key(key)) {
        result = own_values()[key - 1U];
    }

    return result;
}

/**
 * @funcname pthread_setspecific
 *
 * @description
 * Sets the value that the calling thread has for a key (POSIX.1-2024). The
 * other threads keep theirs.
 *
 * @params
 * @table
 * @row{key, pthread_key_t, [in] The key.}
 * @row{value, const void *, [in] The value, usually the address of memory that
 *   belongs to the thread.}
 * @endtable
 *
 * @return 0; EINVAL if it is no key.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01}: If @p key is a key,
 *   @p pthread_setspecific() shall set the value of the calling thread for it
 *   to @p value, leave those of the other threads as they are, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_058}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}: If @p key is no key,
 *   @p pthread_setspecific() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_058, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01}: If @p is_key()
 *   returns true for @p key, @p pthread_setspecific() shall store @p value in
 *   the element with the index @p key minus 1 of the values at the address that
 *   @p own_values() returns, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}: If @p is_key()
 *   returns false for @p key, @p pthread_setspecific() shall return
 *   @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}
 * 2. If @p{is_key(key)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}
 *    1. Set @p{own_values()[key - 1U]} to @p{(void *) value}.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_PTHREAD_SETSPECIFIC_02}
 *
 * @calls
 * - is_key()
 * - own_values()
 */
int pthread_setspecific(pthread_key_t key, const void *value)
{
    int result = EINVAL;

    if (is_key(key)) {
        /*
	MISRA C:2025 Rule 11.8 deviation: the standard pthread_setspecific()
	takes a pointer to const, and pthread_getspecific() gives the same
	address back as a pointer to an object that isn't const. The library
	doesn't write through it.
        */
        own_values()[key - 1U] = (void *) value;
        result = 0;
    }

    return result;
}

/**
 * @funcname call_destructors
 *
 * @description
 * Gives each value of a thread that has a destructor to it, once.
 *
 * @params
 * @table
 * @row{values, void **, [in,out] The values of the thread.}
 * @endtable
 *
 * @return Whether there was such a value.
 *
 * @globals
 * @table
 * @row{posix_config_destructors, __libc_destructor_fn_t[], The destructors of
 *   the keys}
 * @row{posix_config_keys_n, const uint32_t, How many keys there can be}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of the key}
 * @row{result, bool, Whether there was such a value}
 * @row{value, void *, The value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}: For each value at
 *   @p values that is not NULL and whose key has a destructor,
 *   @p call_destructors() shall set the value to NULL and then call the
 *   destructor once with the value from before.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}: @p call_destructors()
 *   shall leave a value whose key has no destructor as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_03}: If it has called a
 *   destructor, @p call_destructors() shall return @p{true}.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_04}: If it has called none,
 *   @p call_destructors() shall return @p{false}.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}: For each index from 0 to
 *   @p{posix_config_keys_n} minus 1, in this order, whose element of @p values
 *   and whose element of @p{posix_config_destructors} are not NULL,
 *   @p call_destructors() shall set the first one to NULL, then call the second
 *   one once with the value from before, and return true at the end.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01,
 *     HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}: If for each index one of
 *   the two elements is NULL, @p call_destructors() shall leave @p values as
 *   they are and return false.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02,
 *     HLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_04}
 *
 * @design
 * 1. Set @p result to false.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}
 * 2. For each @p i from @p{0U} to @p{posix_config_keys_n - 1U}:
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}
 *    1. Set @p value to @p{values[i]}.
 *    2. If @p value is not NULL and @p{posix_config_destructors[i]} is not
 *       NULL:
 *       1. Set @p{values[i]} to NULL.
 *          @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}
 *       2. Call the function @p{posix_config_destructors[i]} with the argument
 *          @p value. @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}
 *       3. Set @p result to true.
 *          @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY_CALL_DESTRUCTORS_02}
 *
 * @calls
 * - `posix_config_destructors[i]()` (indirect)
 */
static bool call_destructors(void **values)
{
    bool result = false;

    for (uint32_t i = 0U; i < posix_config_keys_n; i++) {
        void *value = values[i];

        if ((value != NULL) && (posix_config_destructors[i] != NULL)) {
            // The destructor may set a new value.
            values[i] = NULL;
            posix_config_destructors[i](value);
            result = true;
        }
    }

    return result;
}

/**
 * @funcname __libc_values_end
 *
 * @description
 * Gives the values of the calling thread to their destructors, as POSIX.1-2024
 * wants it at the end of a thread. If destructors set new values, they are
 * called again, but at most four times each. After that, the thread has no
 * value any more, as a new one.
 *
 * @globals
 * @table
 * @row{posix_config_keys_n, const uint32_t, How many keys there can be}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, How often the destructors were called, and then the index
 *   of a key}
 * @row{is_done, bool, Whether no value had a destructor the last time}
 * @row{values, void **, The values of the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01}:
 *   @p{__libc_values_end()} shall give each value of the calling thread that is
 *   not NULL to the destructor of its key, if it has one.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_02}: If a destructor sets
 *   a value for a key with a destructor, @p{__libc_values_end()} shall do the
 *   same again, until there is no such value, but not more than 4 times in all.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_03}: After that, all values
 *   of the calling thread shall be NULL.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01}:
 *   @p{__libc_values_end()} shall call @p call_destructors() with the address
 *   that @p own_values() returns, until it returns false, but not more than
 *   @p{PTHREAD_DESTRUCTOR_ITERATIONS} times.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01,
 *     HLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_02}: After that,
 *   @p{__libc_values_end()} shall set the @p{posix_config_keys_n} elements at
 *   this address to NULL.
 *   @traced_from{HLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_03}
 *
 * @design
 * 1. Call @p own_values(), and store the result in @p values.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_02}
 * 2. Set @p is_done to false.
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01}
 * 3. For each @p i from @p{0U} to @p{PTHREAD_DESTRUCTOR_ITERATIONS - 1}, as
 *    long as @p is_done is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_01}
 *    1. Set @p is_done to whether @p{call_destructors(values)} is false.
 * 4. For each @p i from @p{0U} to @p{posix_config_keys_n - 1U}:
 *    @llrref{LLRQ_LIBC_PTHREAD_KEY___LIBC_VALUES_END_02}
 *    1. Set @p{values[i]} to NULL.
 *
 * @calls
 * - own_values()
 * - call_destructors()
 */
void __libc_values_end(void)
{
    void **values = own_values();
    bool is_done = false;

    for (uint32_t i = 0U;
         (i < (uint32_t) PTHREAD_DESTRUCTOR_ITERATIONS) && !is_done; i++) {
        is_done = !call_destructors(values);
    }
    for (uint32_t i = 0U; i < posix_config_keys_n; i++) {
        values[i] = NULL;
    }
}
