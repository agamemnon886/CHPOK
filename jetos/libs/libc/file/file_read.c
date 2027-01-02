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

// How read() and the streams of libc read from a file.

/**
 * @file
 * How read() and the streams read from a file.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname read_file
 *
 * @description
 * Reads from an open file, from its offset on. The caller is in the critical
 * section of the file. Another thread or partition that writes to the file
 * meanwhile is seen with all of a write() or nothing of it.
 *
 * @params
 * @table
 * @row{file, __libc_file_t *, [in,out] What the library knows of the open
 *   file.}
 * @row{descriptor, const __libc_descriptor_t *, [in] What its descriptor refers
 *   to: a file or directory, or the root directory.}
 * @row{buf, void *, [out] The array for the bytes.}
 * @row{nbyte, size_t, [in] How many bytes it has.}
 * @row{result, ssize_t *, [out] How many bytes were read.}
 * @endtable
 *
 * @return 0; EISDIR for a directory; an error number of the kernel.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{part, jet_file_part_t, The part of the file}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE_READ_READ_FILE_01}: If the file is open for reading,
 *   @p read_file() shall read up to @p nbyte bytes from its offset on, but none
 *   behind its end, into @p{buf}, move the offset behind them, store their
 *   number at @p result and return 0.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE_READ_READ_FILE_01}
 * - @hlrid{HLRQ_LIBC_FILE_READ_READ_FILE_02}: If it is a directory,
 *   @p read_file() shall return @p{EISDIR}, and the offset stays.
 *   @traced_from{SRQ_LIBC_FILE_011}
 *   @traces_to{LLRQ_LIBC_FILE_READ_READ_FILE_02,
 *     LLRQ_LIBC_FILE_READ_READ_FILE_03}
 * - @hlrid{HLRQ_LIBC_FILE_READ_READ_FILE_03}: If the file is not open for
 *   reading, or the partition may not write to the array, @p read_file() shall
 *   return the error number for it, and the offset stays.
 *   @traced_from{SRQ_LIBC_FILE_011}
 *   @traces_to{LLRQ_LIBC_FILE_READ_READ_FILE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE_READ_READ_FILE_01}: If the @p type of @p descriptor
 *   is @p{DESCRIPTOR_FILE}, and @p jet_file_read() returns 0 for its
 *   @p{object}, @p{buf}, and a part with the @p offset of @p file and the
 *   @p size @p{nbyte}, @p read_file() shall add the @p size that is in the part
 *   then to the @p offset of @p{file}, store it at @p result and return 0.
 *   @traced_from{HLRQ_LIBC_FILE_READ_READ_FILE_01}
 * - @llrid{LLRQ_LIBC_FILE_READ_READ_FILE_02}: If @p jet_file_read() does not
 *   return 0, @p read_file() shall return its result without writing.
 *   @traced_from{HLRQ_LIBC_FILE_READ_READ_FILE_02,
 *     HLRQ_LIBC_FILE_READ_READ_FILE_03}
 * - @llrid{LLRQ_LIBC_FILE_READ_READ_FILE_03}: If the @p type is not
 *   @p{DESCRIPTOR_FILE}, @p read_file() shall return @p{EISDIR} without a
 *   system call.
 *   @traced_from{HLRQ_LIBC_FILE_READ_READ_FILE_02}
 *
 * @design
 * 1. Set @p part to a part with the @p offset @p{(uint64_t) file->offset} and
 *    the @p size @p{nbyte}. @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_01}
 * 2. Set @p error to @p{EISDIR}. @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_03}
 * 3. If @p{descriptor->type} is equal to @p{DESCRIPTOR_FILE}:
 *    @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_01},
 *    @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_02}
 *    1. Call @p jet_file_read() with the arguments @p{descriptor->object},
 *       @p buf and the address of @p part, and store the result in @p error.
 * 4. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_01}
 *    1. Add @p{(off_t) part.size} to @p{file->offset}.
 *    2. Set @p{*result} to @p{(ssize_t) part.size}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_01},
 *    @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_02},
 *    @llrref{LLRQ_LIBC_FILE_READ_READ_FILE_03}
 *
 * @calls
 * - jet_file_read()
 */
static int read_file(__libc_file_t *file, const __libc_descriptor_t *descriptor,
                     void *buf, size_t nbyte, ssize_t *result)
{
    jet_file_part_t part = {
        .offset = (uint64_t) file->offset, .size = nbyte
    };
    int error = EISDIR;

    if (descriptor->type == DESCRIPTOR_FILE) {
        error = jet_file_read(descriptor->object, buf, &part);
    }
    if (error == 0) {
        file->offset += (off_t) part.size;
        *result = (ssize_t) part.size;
    }

    return error;
}

/**
 * @funcname __libc_file_read
 *
 * @description
 * Reads from a file, or from the standard input, which is always at its end: a
 * partition has no input device. read() and the streams of libc call it. It
 * reads from no socket: a thread could have to wait there, and it must not do
 * that while it is in the critical section of a stream.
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
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @row{result, ssize_t, The number to return}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01}: If @p fildes is that of a
 *   file that is open for reading, @p{__libc_file_read()} shall read up to
 *   @p nbyte bytes from the offset on into @p{buf}, move the offset behind
 *   them, and return their number, 0 at the end of the file.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01}
 * - @hlrid{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02}: If @p fildes is that of
 *   the standard input, @p{__libc_file_read()} shall return 0.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_STDIO_024}
 *   @traces_to{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02}
 * - @hlrid{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}: If @p fildes is not open,
 *   is open for writing only, or is that of a socket, a shared memory object or
 *   a message queue, @p{__libc_file_read()} shall set @p errno to @p{EBADF} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_STDIO_042, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01,
 *     LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}
 * - @hlrid{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_04}: If a file cannot be read
 *   for another reason, @p{__libc_file_read()} shall set @p errno to the error
 *   number for this reason and return -1: @p{EISDIR} for a directory, and
 *   @p{EFAULT} if the partition may not write to the array.
 *   @traced_from{SRQ_LIBC_FILE_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01}: If @p{__libc_file_begin()}
 *   does not return NULL for @p{fildes}, @p{__libc_file_read()} shall call
 *   @p read_file() once, then @p{__libc_file_end()} once, call
 *   @p{__libc_result()} once with the result of @p{read_file()}, and return the
 *   number that this one has stored, or -1 if it has stored none.
 *   @traced_from{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01,
 *     HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03,
 *     HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_04}
 * - @llrid{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02}: If @p{__libc_file_begin()}
 *   returns NULL, the @p type of the descriptor is @p{DESCRIPTOR_STREAM}, and
 *   its @p may_write is false, @p{__libc_file_read()} shall call
 *   @p{__libc_result()} once with 0 and return 0.
 *   @traced_from{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02}
 * - @llrid{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}: If @p{__libc_file_begin()}
 *   returns NULL, and the @p type is not @p{DESCRIPTOR_STREAM} or @p may_write
 *   is true, @p{__libc_file_read()} shall call @p{__libc_result()} once with
 *   @p{EBADF} and return -1.
 *   @traced_from{HLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01}
 * 2. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01},
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}
 * 3. Set @p error to @p{EBADF}.
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}
 * 4. If @p file is not NULL: @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01}
 *    1. Call @p read_file() with the arguments @p file, the address of
 *       @p descriptor, @p buf, @p nbyte and the address of @p result, and store
 *       the result in @p error.
 *    2. Call @p{__libc_file_end()} with the argument @p{file}.
 * 5. Otherwise, if @p{descriptor.type} is equal to @p{DESCRIPTOR_STREAM} and
 *    @p{descriptor.may_write} is false:
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02}
 *    1. Set @p result to @p 0.
 *    2. Set @p error to @p 0.
 * 6. Call @p{__libc_result()} with the argument @p{error}, and discard the
 *    result. @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01},
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02},
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}
 * 7. Return @p result. @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_01},
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_02},
 *    @llrref{LLRQ_LIBC_FILE_READ___LIBC_FILE_READ_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - read_file()
 * - `__libc_file_end()`
 * - `__libc_result()`
 */
ssize_t __libc_file_read(int fildes, void *buf, size_t nbyte)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    ssize_t result = -1;
    int error = EBADF;

    if (file != NULL) {
        error = read_file(file, &descriptor, buf, nbyte, &result);
        __libc_file_end(file);
    } else if ((descriptor.type == DESCRIPTOR_STREAM) &&
               !descriptor.may_write) {
        // The console gives no input: this is its end.
        result = 0;
        error = 0;
    } else {
        // It isn't open for reading, or not a file.
    }
    (void) __libc_result(error);

    return result;
}
