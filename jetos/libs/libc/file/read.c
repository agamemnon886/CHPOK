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
 * Modified by Kirill Brazhnikov, 2027-01-02: what read() does with a file is in
 * file_read.c, for the streams, too.
 */

// read() of libc.

/**
 * @file
 * read().
 */

#include <stddef.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include "file_internal.h"

/**
 * @funcname read
 *
 * @description
 * Reads from what a descriptor refers to (POSIX). From a socket, it receives a
 * message as recv() does.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @row{buf, void *, [out] The array for the bytes.}
 * @row{nbyte, size_t, [in] How many bytes it has.}
 * @endtable
 *
 * @return How many bytes were read, 0 at the end, or -1 with the error number
 *         in errno.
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
 * - @hlrid{HLRQ_LIBC_READ_READ_01}: If @p fildes is that of a file that is open
 *   for reading, @p read() shall read up to @p nbyte bytes from the offset on
 *   into @p{buf}, move the offset behind them, and return their number, 0 at
 *   the end of the file.
 *   @traced_from{SRQ_LIBC_FILE_011}
 *   @traces_to{LLRQ_LIBC_READ_READ_01}
 * - @hlrid{HLRQ_LIBC_READ_READ_02}: If @p fildes is that of the standard input,
 *   @p read() shall return 0.
 *   @traced_from{SRQ_LIBC_FILE_011}
 *   @traces_to{LLRQ_LIBC_READ_READ_01}
 * - @hlrid{HLRQ_LIBC_READ_READ_03}: If @p fildes is that of a socket, @p read()
 *   shall do and return the same as @p recv() without flags.
 *   @traced_from{SRQ_LIBC_FILE_011}
 *   @traces_to{LLRQ_LIBC_READ_READ_02}
 * - @hlrid{HLRQ_LIBC_READ_READ_04}: If @p fildes is not open, is open for
 *   writing only, or is that of a shared memory object or a message queue,
 *   @p read() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_READ_READ_01}
 * - @hlrid{HLRQ_LIBC_READ_READ_05}: If a file cannot be read for another
 *   reason, @p read() shall set @p errno to the error number for this reason
 *   and return -1: @p{EISDIR} for a directory, and @p{EFAULT} if the partition
 *   may not write to the array.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_READ_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_READ_READ_01}: If the @p type of the result of
 *   @p{__libc_descriptor_get()} for @p fildes is not @p{DESCRIPTOR_SOCKET},
 *   @p read() shall return the result of @p{__libc_file_read()} for @p{fildes},
 *   @p buf and @p nbyte.
 *   @traced_from{HLRQ_LIBC_READ_READ_01, HLRQ_LIBC_READ_READ_02,
 *     HLRQ_LIBC_READ_READ_04, HLRQ_LIBC_READ_READ_05}
 * - @llrid{LLRQ_LIBC_READ_READ_02}: If the @p type is @p{DESCRIPTOR_SOCKET},
 *   @p read() shall return the result of @p recv() for @p{fildes}, @p{buf},
 *   @p nbyte and 0.
 *   @traced_from{HLRQ_LIBC_READ_READ_03}
 *
 * @design
 * 1. If @p{__libc_descriptor_get(fildes).type} is equal to
 *    @p{DESCRIPTOR_SOCKET}: @llrref{LLRQ_LIBC_READ_READ_01},
 *    @llrref{LLRQ_LIBC_READ_READ_02}
 *    1. Set @p result to @p{recv(fildes, buf, nbyte, 0)}.
 *       @llrref{LLRQ_LIBC_READ_READ_02}
 * 2. Otherwise: @llrref{LLRQ_LIBC_READ_READ_01}
 *    1. Set @p result to @p{__libc_file_read(fildes, buf, nbyte)}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_READ_READ_01},
 *    @llrref{LLRQ_LIBC_READ_READ_02}
 *
 * @calls
 * - `__libc_descriptor_get()`
 * - recv()
 * - `__libc_file_read()`
 */
ssize_t read(int fildes, void *buf, size_t nbyte)
{
    ssize_t result;

    if (__libc_descriptor_get(fildes).type == DESCRIPTOR_SOCKET) {
        result = recv(fildes, buf, nbyte, 0);
    } else {
        result = __libc_file_read(fildes, buf, nbyte);
    }

    return result;
}
