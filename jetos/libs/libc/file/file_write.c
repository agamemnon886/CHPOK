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

// How write() and the streams of libc write to a file or to the console.

/**
 * @file
 * How write() and the streams write to a file or to the console.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <core/syscall.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname write_file
 *
 * @description
 * Writes to an open file, from its offset on, or at its end if it was opened
 * with O_APPEND. The caller is in the critical section of the file. It waits
 * for other changes of this partition: the kernel prepares only one change of a
 * volume at a time.
 *
 * @params
 * @table
 * @row{file, __libc_file_t *, [in,out] What the library knows of the open
 *   file.}
 * @row{descriptor, const __libc_descriptor_t *, [in] What its descriptor refers
 *   to: a file or directory, or the root directory.}
 * @row{buf, const void *, [in] The bytes.}
 * @row{nbyte, size_t, [in] How many there are.}
 * @row{result, ssize_t *, [out] How many bytes were written.}
 * @endtable
 *
 * @return 0; EBADF for the root directory; an error number of the kernel.
 *
 * @globals
 * @table
 * @row{__libc_change_section, msection_t, The critical section of what changes
 *   the volumes, and of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, jet_file_part_t, The part of the file}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_01}: If the file is open for
 *   writing, and the volume has room for bytes at this place, @p write_file()
 *   shall write the bytes at @p buf to it, or as many of them as there is room
 *   for, move the offset behind them, store their number at @p result and
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01,
 *     LLRQ_LIBC_FILE_WRITE_WRITE_FILE_02}
 * - @hlrid{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_02}: If it is the root directory,
 *   @p write_file() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_012}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_04}
 * - @hlrid{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_03}: If nothing can be written,
 *   @p write_file() shall return the error number for the reason, and the
 *   offset stays.
 *   @traced_from{SRQ_LIBC_FILE_012}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01}: If the @p type of @p descriptor
 *   is @p{DESCRIPTOR_FILE}, and @p jet_file_write() returns 0 for its
 *   @p{object}, @p{buf}, and a part with the @p offset of @p file and the
 *   @p size @p{nbyte}, @p write_file() shall set the @p offset of @p file to
 *   the sum of the @p offset and the @p size that are in the part then, store
 *   this @p size at @p result and return 0.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_01}
 * - @llrid{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_02}: @p write_file() shall call
 *   @p jet_file_write() in the critical section @p{__libc_change_section}.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_01}
 * - @llrid{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_03}: If @p jet_file_write() does not
 *   return 0, @p write_file() shall return its result without writing.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_03}
 * - @llrid{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_04}: If the @p type is not
 *   @p{DESCRIPTOR_FILE}, @p write_file() shall return @p{EBADF} without a
 *   system call.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE_WRITE_FILE_02}
 *
 * @design
 * 1. Set @p part to a part with the @p offset @p{(uint64_t) file->offset} and
 *    the @p size @p{nbyte}. @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01}
 * 2. Set @p error to @p{EBADF}. @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_04}
 * 3. If @p{descriptor->type} is equal to @p{DESCRIPTOR_FILE}:
 *    @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01},
 *    @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_02},
 *    @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_03}
 *    1. Call @p msection_enter() with the address of @p{__libc_change_section}.
 *       @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_02}
 *    2. Call @p jet_file_write() with the arguments @p{descriptor->object},
 *       @p buf and the address of @p part, and store the result in @p error.
 *       @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01},
 *       @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_03}
 *    3. Call @p msection_leave() with the address of @p{__libc_change_section}.
 *       @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_02}
 * 4. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01}
 *    1. Set @p{file->offset} to @p{(off_t) part.offset + (off_t) part.size}.
 *    2. Set @p{*result} to @p{(ssize_t) part.size}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_01},
 *    @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_03},
 *    @llrref{LLRQ_LIBC_FILE_WRITE_WRITE_FILE_04}
 *
 * @calls
 * - msection_enter()
 * - jet_file_write()
 * - msection_leave()
 */
static int write_file(__libc_file_t *file,
                      const __libc_descriptor_t *descriptor, const void *buf,
                      size_t nbyte, ssize_t *result)
{
    jet_file_part_t part = {
        .offset = (uint64_t) file->offset, .size = nbyte
    };
    // Nobody can open the root directory for writing.
    int error = EBADF;

    if (descriptor->type == DESCRIPTOR_FILE) {
        msection_enter(&__libc_change_section);
        error = jet_file_write(descriptor->object, buf, &part);
        msection_leave(&__libc_change_section);
    }
    if (error == 0) {
        // With O_APPEND, the kernel has chosen the offset.
        file->offset = (off_t) part.offset + (off_t) part.size;
        *result = (ssize_t) part.size;
    }

    return error;
}

/**
 * @funcname __libc_file_write
 *
 * @description
 * Writes to a file, or to the console for the standard output and the standard
 * error output. write() and the streams of libc call it. It writes to no
 * socket: a thread could have to wait there, and it must not do that while it
 * is in the critical section of a stream.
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
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @row{result, ssize_t, The number to return}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01}: If @p fildes is that of
 *   a file that is open for writing, @p{__libc_file_write()} shall write the
 *   bytes at @p buf to it, from the offset on or, with @p{O_APPEND}, at its
 *   end, move the offset behind them, and return their number, which is less
 *   than @p nbyte if the volume has no room for more.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01}
 * - @hlrid{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02}: If @p fildes is that of
 *   the standard output or the standard error output, @p{__libc_file_write()}
 *   shall write the bytes to the console and return @p{nbyte}.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02}
 * - @hlrid{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03}: If @p fildes is not
 *   open, is open for reading only, or is that of a directory, a socket, a
 *   shared memory object or a message queue, @p{__libc_file_write()} shall set
 *   @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_STDIO_042, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01,
 *     LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}
 * - @hlrid{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}: If the partition may not
 *   read the bytes, @p{__libc_file_write()} shall set @p errno to @p{EFAULT}
 *   and return -1.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01,
 *     LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03}
 * - @hlrid{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_05}: If the volume has no
 *   room for any byte, @p{__libc_file_write()} shall set @p errno to
 *   @p{ENOSPC}, or to @p{EFBIG} if no file can be so large, and return -1.
 *   @traced_from{SRQ_LIBC_FILE_012, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01}: If
 *   @p{__libc_file_begin()} does not return NULL for @p{fildes},
 *   @p{__libc_file_write()} shall call @p write_file() once, then
 *   @p{__libc_file_end()} once, call @p{__libc_result()} once with the result
 *   of @p{write_file()}, and return the number that this one has stored, or -1
 *   if it has stored none.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01,
 *     HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03,
 *     HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04,
 *     HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_05}
 * - @llrid{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02}: If
 *   @p{__libc_file_begin()} returns NULL, the @p type of the descriptor is
 *   @p{DESCRIPTOR_STREAM}, its @p may_write is true, and
 *   @p jet_console_write_user() returns 0 for @p buf and @p{nbyte},
 *   @p{__libc_file_write()} shall return @p{nbyte}.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02}
 * - @llrid{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03}: If
 *   @p jet_console_write_user() does not return 0, @p{__libc_file_write()}
 *   shall call @p{__libc_result()} once with its result and return -1.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}
 * - @llrid{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}: If
 *   @p{__libc_file_begin()} returns NULL, and the @p type is not
 *   @p{DESCRIPTOR_STREAM} or @p may_write is false, @p{__libc_file_write()}
 *   shall call @p{__libc_result()} once with @p{EBADF} and return -1.
 *   @traced_from{HLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01}
 * 2. Set @p result to @p{-1}.
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}
 * 3. Set @p error to @p{EBADF}.
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}
 * 4. If @p file is not NULL: @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01}
 *    1. Call @p write_file() with the arguments @p file, the address of
 *       @p descriptor, @p buf, @p nbyte and the address of @p result, and store
 *       the result in @p error.
 *    2. Call @p{__libc_file_end()} with the argument @p{file}.
 * 5. Otherwise, if @p{descriptor.type} is equal to @p{DESCRIPTOR_STREAM} and
 *    @p{descriptor.may_write} is true:
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03}
 *    1. Set @p error to @p{jet_console_write_user(buf, nbyte)}.
 *    2. If @p error is equal to @p 0:
 *       @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02}
 *       1. Set @p result to @p{(ssize_t) nbyte}.
 * 6. Call @p{__libc_result()} with the argument @p{error}, and discard the
 *    result. @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}
 * 7. Return @p result. @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_01},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_02},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_03},
 *    @llrref{LLRQ_LIBC_FILE_WRITE___LIBC_FILE_WRITE_04}
 *
 * @calls
 * - `__libc_file_begin()`
 * - write_file()
 * - `__libc_file_end()`
 * - jet_console_write_user()
 * - `__libc_result()`
 */
ssize_t __libc_file_write(int fildes, const void *buf, size_t nbyte)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    ssize_t result = -1;
    int error = EBADF;

    if (file != NULL) {
        error = write_file(file, &descriptor, buf, nbyte, &result);
        __libc_file_end(file);
    } else if ((descriptor.type == DESCRIPTOR_STREAM) &&
               descriptor.may_write) {
        error = jet_console_write_user(buf, nbyte);
        if (error == 0) {
            result = (ssize_t) nbyte;
        }
    } else {
        // It isn't open for writing, or not a file.
    }
    (void) __libc_result(error);

    return result;
}
