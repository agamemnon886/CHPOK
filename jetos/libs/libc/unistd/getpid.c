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

// getpid() of libc.

/**
 * @file
 * getpid() of libc.
 */

#include <unistd.h>
#include <core/syscall.h>

/**
 * @funcname getpid
 *
 * @description
 * Gives the ID of the calling process (POSIX.1-2024), which is the partition:
 * its Identifier in the configuration, and 1. An Identifier can be 0, but not
 * the ID of a process.
 *
 * @return The ID.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, pok_partition_status_t, What the kernel tells about the
 *   partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETPID_GETPID_01}: @p getpid() shall return the identifier
 *   that the configuration gives to the partition, plus 1.
 *   @traced_from{SRQ_LIBC_UNISTD_005}
 *   @traces_to{LLRQ_LIBC_GETPID_GETPID_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETPID_GETPID_01}: @p getpid() shall call
 *   @p pok_current_partition_get_status() once, and return @p id of the status
 *   that it gives, plus 1.
 *   @traced_from{HLRQ_LIBC_GETPID_GETPID_01}
 *
 * @design
 * 1. Set @p status to a structure whose members are 0.
 *    @llrref{LLRQ_LIBC_GETPID_GETPID_01}
 * 2. Call @p pok_current_partition_get_status() with the address of @p status,
 *    and discard the result. @llrref{LLRQ_LIBC_GETPID_GETPID_01}
 * 3. Return @p{(pid_t) status.id + 1}. @llrref{LLRQ_LIBC_GETPID_GETPID_01}
 *
 * @calls
 * - pok_current_partition_get_status()
 */
pid_t getpid(void)
{
    pok_partition_status_t status = { .id = 0U };

    (void) pok_current_partition_get_status(&status);

    return (pid_t) status.id + 1;
}
