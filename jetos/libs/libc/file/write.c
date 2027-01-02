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
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: what write() does with a file or
 * the console is in file_write.c, for the streams, too.
 */

// write() of libc.

/**
 * @file
 * write().
 */

#include <stddef.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include "file_internal.h"

/**
 * @funcname write
 *
 * @description
 * Writes to what a descriptor refers to (POSIX). To a socket, it sends a
 * message as send() does. The standard output and the standard error output are
 * the console at the start: what the streams still have in their buffers is not
 * written before.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @row{buf, const void *, [in] The bytes.}
 * @row{nbyte, size_t, [in] How many there are.}
 * @endtable
 *
 * @return How many bytes were written, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, ssize_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_WRITE_WRITE_01}: If @p fildes is that of a file that is
 *   open for writing, @p write() shall write the bytes at @p buf to it, from
 *   the offset on or, with @p{O_APPEND}, at its end, move the offset behind
 *   them, and return their number, which is less than @p nbyte if the volume
 *   has no room for more.
 *   @traced_from{SRQ_LIBC_FILE_012}
 *   @traces_to{LLRQ_LIBC_WRITE_WRITE_01}
 * - @hlrid{HLRQ_LIBC_WRITE_WRITE_02}: If @p fildes is that of the standard
 *   output or the standard error output, @p write() shall write the bytes to
 *   the console and return @p{nbyte}.
 *   @traced_from{SRQ_LIBC_FILE_012}
 *   @traces_to{LLRQ_LIBC_WRITE_WRITE_01}
 * - @hlrid{HLRQ_LIBC_WRITE_WRITE_03}: If @p fildes is that of a socket,
 *   @p write() shall do and return the same as @p send() without flags.
 *   @traced_from{SRQ_LIBC_FILE_012}
 *   @traces_to{LLRQ_LIBC_WRITE_WRITE_02}
 * - @hlrid{HLRQ_LIBC_WRITE_WRITE_04}: If @p fildes is not open, is open for
 *   reading only, or is that of a directory, a shared memory object or a
 *   message queue, @p write() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_WRITE_WRITE_01}
 * - @hlrid{HLRQ_LIBC_WRITE_WRITE_05}: If the partition may not read the bytes,
 *   @p write() shall set @p errno to @p{EFAULT} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_WRITE_WRITE_01}
 * - @hlrid{HLRQ_LIBC_WRITE_WRITE_06}: If the volume has no room for any byte,
 *   @p write() shall set @p errno to @p{ENOSPC}, or to @p{EFBIG} if no file can
 *   be so large, and return -1.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_WRITE_WRITE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_WRITE_WRITE_01}: If the @p type of the result of
 *   @p{__libc_descriptor_get()} for @p fildes is not @p{DESCRIPTOR_SOCKET},
 *   @p write() shall return the result of @p{__libc_file_write()} for
 *   @p{fildes}, @p buf and @p nbyte.
 *   @traced_from{HLRQ_LIBC_WRITE_WRITE_01, HLRQ_LIBC_WRITE_WRITE_02,
 *     HLRQ_LIBC_WRITE_WRITE_04, HLRQ_LIBC_WRITE_WRITE_05,
 *     HLRQ_LIBC_WRITE_WRITE_06}
 * - @llrid{LLRQ_LIBC_WRITE_WRITE_02}: If the @p type is @p{DESCRIPTOR_SOCKET},
 *   @p write() shall return the result of @p send() for @p{fildes}, @p{buf},
 *   @p nbyte and 0.
 *   @traced_from{HLRQ_LIBC_WRITE_WRITE_03}
 *
 * @design
 * 1. If @p{__libc_descriptor_get(fildes).type} is equal to
 *    @p{DESCRIPTOR_SOCKET}: @llrref{LLRQ_LIBC_WRITE_WRITE_01},
 *    @llrref{LLRQ_LIBC_WRITE_WRITE_02}
 *    1. Set @p result to @p{send(fildes, buf, nbyte, 0)}.
 *       @llrref{LLRQ_LIBC_WRITE_WRITE_02}
 * 2. Otherwise: @llrref{LLRQ_LIBC_WRITE_WRITE_01}
 *    1. Set @p result to @p{__libc_file_write(fildes, buf, nbyte)}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_WRITE_WRITE_01},
 *    @llrref{LLRQ_LIBC_WRITE_WRITE_02}
 *
 * @calls
 * - `__libc_descriptor_get()`
 * - send()
 * - `__libc_file_write()`
 */
ssize_t write(int fildes, const void *buf, size_t nbyte)
{
    ssize_t result;

    if (__libc_descriptor_get(fildes).type == DESCRIPTOR_SOCKET) {
        result = send(fildes, buf, nbyte, 0);
    } else {
        result = __libc_file_write(fildes, buf, nbyte);
    }

    return result;
}
