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
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * errno of libc: the error number of each process of the partition, kept in the
 * data that the kernel shares with the partition (jetos/libs/libc/docs, chapter
 * "Error numbers").
 */

#include <errno.h>
#include <kernel_shared_data.h>

/**
 * @funcname __errno_location
 *
 * @description
 * Gives the address of the error number of the calling process, which the
 * macro @p{errno} of @p{<errno.h>} reads and writes. Each process of the
 * partition has its own: the member @p errno_value of its element of the
 * shared data of the threads (the kernel sets @p{kshd.current_thread_id} to
 * the index of the running process).
 *
 * @return The address of the errno of the calling process.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (the current thread, the data of each thread)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ERRNO___ERRNO_LOCATION_01}: @p{__errno_location()} shall
 *   return the address of the error number of the calling process, an object
 *   of type @p int that no other process of the partition uses.
 *   @traced_from{SRQ_LIBC_ERRNO_001}
 *   @traces_to{LLRQ_LIBC_ERRNO___ERRNO_LOCATION_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ERRNO___ERRNO_LOCATION_01}: @p{__errno_location()} shall
 *   return the address of the member @p errno_value of the element of
 *   @p{kshd.tshd} whose index is @p{kshd.current_thread_id}.
 *   @traced_from{HLRQ_LIBC_ERRNO___ERRNO_LOCATION_01}
 *
 * @design
 * 1. Return @p{&kshd.tshd[kshd.current_thread_id].errno_value}.
 *    @llrref{LLRQ_LIBC_ERRNO___ERRNO_LOCATION_01}
 *
 * @calls
 * None.
 */
int *__errno_location(void)
{
    return &kshd.tshd[kshd.current_thread_id].errno_value;
}

/**
 * @funcname __errno_init
 *
 * @description
 * Sets the error number of every process of the partition to 0. The start of
 * the partition (pok_partition_start()) calls it before anything else, at
 * every start and restart of the partition, so that the main process and
 * each process that the partition creates start with errno 0.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (the number of threads, the data of each thread)}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, pok_thread_id_t, The index of the thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ERRNO___ERRNO_INIT_01}: @p{__errno_init()} shall set the
 *   error number of every process of the partition to 0.
 *   @traced_from{SRQ_LIBC_ERRNO_002}
 *   @traces_to{LLRQ_LIBC_ERRNO___ERRNO_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ERRNO___ERRNO_INIT_01}: @p{__errno_init()} shall set the
 *   member @p errno_value of each of the first @p{kshd.max_n_threads}
 *   elements of @p{kshd.tshd} to 0.
 *   @traced_from{HLRQ_LIBC_ERRNO___ERRNO_INIT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_ERRNO___ERRNO_INIT_01}
 *    1. Set @p{kshd.tshd[i].errno_value} to @p 0.
 *
 * @calls
 * None.
 */
void __errno_init(void)
{
    pok_thread_id_t i;

    for (i = 0U; i < kshd.max_n_threads; i++)
    {
        kshd.tshd[i].errno_value = 0;
    }
}
