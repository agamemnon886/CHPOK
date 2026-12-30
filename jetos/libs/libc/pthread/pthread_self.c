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
 */

// The IDs of threads: pthread_self() and pthread_equal() of libc.

/**
 * @file
 * pthread_self() and pthread_equal() of libc.
 */

#include <pthread.h>
#include <kernel_shared_data.h>

/**
 * @funcname pthread_self
 *
 * @description
 * Gives the ID of the calling thread (POSIX.1-2024).
 *
 * @return The ID, which is never PTHREAD_NULL in a thread.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition: the ID of the current process}
 * @endtable
 *
 * @locals
 * @table
 * @row{self, pthread_t, The ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_SELF_PTHREAD_SELF_01}: @p pthread_self() shall
 *   return the ID of the calling thread, the one that @p pthread_create() has
 *   stored for it.
 *   @traced_from{SRQ_LIBC_PTHREAD_008}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_SELF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_SELF_01}: @p pthread_self() shall
 *   return an ID whose @p{__id} is @p{kshd.current_thread_id}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SELF_PTHREAD_SELF_01}
 *
 * @design
 * 1. Set @p{self.__id} to @p kshd.current_thread_id.
 *    @llrref{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_SELF_01}
 * 2. Return @p self. @llrref{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_SELF_01}
 *
 * @calls
 * None.
 */
pthread_t pthread_self(void)
{
    pthread_t self = { .__id = kshd.current_thread_id };

    return self;
}

/**
 * @funcname pthread_equal
 *
 * @description
 * Tells whether two IDs are those of the same thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{t1, pthread_t, [in] The first ID.}
 * @row{t2, pthread_t, [in] The second ID.}
 * @endtable
 *
 * @return 1 if they are, 0 if not.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_01}: If @p t1 and @p t2 are the
 *   ID of the same thread, or both are @p{PTHREAD_NULL}, @p pthread_equal()
 *   shall return 1.
 *   @traced_from{SRQ_LIBC_PTHREAD_009}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_02}: If @p t1 and @p t2 are the
 *   IDs of two threads, or one of them is @p{PTHREAD_NULL}, @p pthread_equal()
 *   shall return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_009}
 *   @traces_to{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_01}: If @p{__id} of @p t1 is
 *   equal to @p{__id} of @p t2, @p pthread_equal() shall return 1.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_02}: If @p{__id} of @p t1 is
 *   not equal to @p{__id} of @p t2, @p pthread_equal() shall return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_02}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_02}
 * 2. If @p{t1.__id} is equal to @p{t2.__id}:
 *    @llrref{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_01}
 *    1. Set @p result to @p 1.
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_SELF_PTHREAD_EQUAL_02}
 *
 * @calls
 * None.
 */
int pthread_equal(pthread_t t1, pthread_t t2)
{
    int result = 0;

    if (t1.__id == t2.__id) {
        result = 1;
    }

    return result;
}
