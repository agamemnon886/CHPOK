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

// How a stream of libc reads and writes through its descriptor.

/**
 * @file
 * How a stream reads and writes through its descriptor.
 */

#include <stdio.h>
#include <unistd.h>
#include <msection.h>
#include "../file/file_internal.h"
#include "stream.h"

const __libc_stream_operations_t __libc_file_operations = {
    .read_bytes = __libc_file_read,
    .write_bytes = __libc_file_write,
    .seek = lseek
};

/**
 * @funcname __libc_stream_leave_console
 *
 * @description
 * Lets a standard stream read and write through its descriptor. At the start,
 * it uses the console without it, so that a partition that only prints does not
 * need the functions for files. close() calls this function before it closes
 * the descriptor of the console: then the stream has none, or that of a file
 * which is opened afterwards.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor: 0, 1 or 2.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__libc_stdin, FILE, The stream stdin}
 * @row{__libc_stdout, FILE, The stream stdout}
 * @row{__libc_stderr, FILE, The stream stderr}
 * @row{__libc_file_operations, const __libc_stream_operations_t, How a stream
 *   reads and writes through its descriptor}
 * @endtable
 *
 * @locals
 * @table
 * @row{streams, FILE *const[3], The standard streams, in the order of their
 *   descriptors}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}:
 *   @p{__libc_stream_leave_console()} shall let the standard stream for the
 *   descriptor @p fildes (@p{stdin} for 0, @p{stdout} for 1, @p{stderr} for 2)
 *   read and write through this descriptor from now on, whatever it refers to.
 *   @traced_from{SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}: In the
 *   critical section @p lock of the standard stream for @p{fildes},
 *   @p{__libc_stream_leave_console()} shall set its @p operations to
 *   @p{__libc_file_operations}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}
 *
 * @design
 * 1. Set the element @p{STDIN_FILENO} of @p streams to @p{stdin}, the element
 *    @p{STDOUT_FILENO} to @p{stdout}, and the element @p{STDERR_FILENO} to
 *    @p{stderr}.
 *    @llrref{LLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}
 * 2. Call @p msection_enter() with the argument @p{&streams[fildes]->lock}.
 *    @llrref{LLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}
 * 3. Set @p{streams[fildes]->operations} to the address of
 *    @p{__libc_file_operations}.
 *    @llrref{LLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}
 * 4. Call @p msection_leave() with the argument @p{&streams[fildes]->lock}.
 *    @llrref{LLRQ_LIBC_STREAM_OPERATIONS___LIBC_STREAM_LEAVE_CONSOLE_01}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void __libc_stream_leave_console(int fildes)
{
    FILE *const streams[STREAMS_STANDARD] = {
        [STDIN_FILENO] = stdin,
        [STDOUT_FILENO] = stdout,
        [STDERR_FILENO] = stderr
    };

    msection_enter(&streams[fildes]->lock);
    streams[fildes]->operations = &__libc_file_operations;
    msection_leave(&streams[fildes]->lock);
}
