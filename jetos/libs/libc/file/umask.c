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

// umask() of libc.

/**
 * @file
 * umask().
 */

#include <sys/stat.h>
#include <sys/types.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

// The permissions that a new file doesn't get. At first, it gets all.
static mode_t mask;

/**
 * @funcname __libc_file_mode
 *
 * @description
 * Takes away the permissions that umask() doesn't let a new file have, and all
 * bits of a mode that are no permissions.
 *
 * @params
 * @table
 * @row{mode, mode_t, [in] The mode that the application wants.}
 * @endtable
 *
 * @return The permissions that the file gets.
 *
 * @globals
 * @table
 * @row{mask, mode_t, The permissions that a new file does not get}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_UMASK___LIBC_FILE_MODE_01}: @p{__libc_file_mode()} shall
 *   return the permission bits of @p mode without those that the last call of
 *   @p umask() has named.
 *   @traced_from{SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_UMASK___LIBC_FILE_MODE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UMASK___LIBC_FILE_MODE_01}: @p{__libc_file_mode()} shall
 *   return the bits of @p mode that are in @p{FILE_PERMISSIONS} and not in
 *   @p{mask}.
 *   @traced_from{HLRQ_LIBC_UMASK___LIBC_FILE_MODE_01}
 *
 * @design
 * 1. Return @p{mode & FILE_PERMISSIONS & ~mask}.
 *    @llrref{LLRQ_LIBC_UMASK___LIBC_FILE_MODE_01}
 *
 * @calls
 * None.
 */
mode_t __libc_file_mode(mode_t mode)
{
    return mode & FILE_PERMISSIONS & ~mask;
}

/**
 * @funcname umask
 *
 * @description
 * Sets the permissions that files, directories, shared memory objects and
 * message queues don't get when the partition creates them (POSIX). At the
 * start, they get all that the partition wants.
 *
 * @params
 * @table
 * @row{cmask, mode_t, [in] These permissions.}
 * @endtable
 *
 * @return Those that were set before.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{mask, mode_t, The permissions that a new file does not get}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, mode_t, The permissions before}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_UMASK_UMASK_01}: @p umask() shall note the permission bits
 *   of @p cmask as those that no new file gets from then on, and return the
 *   ones of the call before, or 0 for the first call.
 *   @traced_from{SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_UMASK_UMASK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UMASK_UMASK_01}: In the critical section
 *   @p{__libc_thread_section}, @p umask() shall set @p mask to the bits of
 *   @p cmask that are in @p{FILE_PERMISSIONS}, and return the value that
 *   @p mask had before.
 *   @traced_from{HLRQ_LIBC_UMASK_UMASK_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_UMASK_UMASK_01}
 * 2. Set @p before to @p mask. @llrref{LLRQ_LIBC_UMASK_UMASK_01}
 * 3. Set @p mask to @p{cmask & FILE_PERMISSIONS}.
 *    @llrref{LLRQ_LIBC_UMASK_UMASK_01}
 * 4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_UMASK_UMASK_01}
 * 5. Return @p before. @llrref{LLRQ_LIBC_UMASK_UMASK_01}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
mode_t umask(mode_t cmask)
{
    mode_t before;

    msection_enter(&__libc_thread_section);
    before = mask;
    mask = cmask & FILE_PERMISSIONS;
    msection_leave(&__libc_thread_section);

    return before;
}
