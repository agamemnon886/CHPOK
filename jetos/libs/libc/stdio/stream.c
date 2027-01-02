/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: thread-safe output:
 * per-stream lock and per-call output buffer.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: essentially
 * Boolean conditions; U suffixes for unsigned constants; discarded
 * results are cast to void; internal linkage for file-local definitions;
 * characters are emitted as char; the console system call's result is
 * discarded explicitly; deviations are documented where a guideline can't
 * be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: increments and
 * assignments are separate statements; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the streams are rewritten: stdin,
 * stdout and stderr are three streams, each with a buffering mode, a buffer of
 * its own and an error indicator; each call of an output function holds the
 * lock of the stream for the whole call; the functions __libc_stream_*()
 * replace the operations of the streams and the output operations. The results
 * of the kernel's services are EOK and the error numbers of POSIX (<errno.h>)
 * instead of the POK_ERRNO_* codes, and their type is int32_t instead of
 * pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. The system call is made with jet_console_write_user() of
 * <uapi/syscall_map_arinc.h>.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: streams for files: a stream
 * reaches the console or its file through its operations. The buffer is written
 * as soon as it is full. New: __libc_stream_sync(), and __libc_stream_write()
 * for several bytes. The functions that write tell how many bytes are lost.
 */

/**
 * @file
 * The streams of libc: the three that a partition has from the start, and the
 * functions with which the output functions write to a stream.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <core/syscall.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 5.10, Rule 21.2 and Rule 11.5 deviation (this file): the
 * streams, their operations and the functions that the other files of the C
 * library call have names reserved for the implementation (__libc_); the output
 * function of vfprintf() gets its output as a pointer to void, which points
 * to a stream_out_t.
 */

/* The functions of the console, below. */
static ssize_t console_read(int fildes, void *buf, size_t nbyte);
static ssize_t console_write(int fildes, const void *buf, size_t nbyte);
static off_t console_seek(int fildes, off_t offset, int whence);

/*
 * How the standard streams reach the console. They don't need the functions for
 * descriptors, which only a POSIX partition has.
 */
static const __libc_stream_operations_t __libc_console_operations = {
    .read_bytes = console_read,
    .write_bytes = console_write,
    .seek = console_seek
};

/* The standard input stream: open for reading only. */
FILE __libc_stdin = {
    .lock = STDIO_STREAM_LOCK_INIT,
    .operations = &__libc_console_operations,
    .fildes = STDIN_FILENO,
    .mode = _IONBF,
    .buffer = __libc_stdin.own,
    .size = BUFSIZ,
    .readable = true
};

/* The standard output stream: the console, unbuffered at the start. */
FILE __libc_stdout = {
    .lock = STDIO_STREAM_LOCK_INIT,
    .operations = &__libc_console_operations,
    .fildes = STDOUT_FILENO,
    .mode = _IONBF,
    .buffer = __libc_stdout.own,
    .size = BUFSIZ,
    .writable = true
};

/* The standard error stream: the console, unbuffered at the start. */
FILE __libc_stderr = {
    .lock = STDIO_STREAM_LOCK_INIT,
    .operations = &__libc_console_operations,
    .fildes = STDERR_FILENO,
    .mode = _IONBF,
    .buffer = __libc_stderr.own,
    .size = BUFSIZ,
    .writable = true
};

FILE *__libc_streams = NULL;
msection_t __libc_streams_section = STDIO_STREAM_LOCK_INIT;

/**
 * @funcname console_read
 *
 * @description
 * Reads for a stream from the console of the partition. The console gives no
 * input.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor, not used.}
 * @row{buf, void *, [in] The array for the bytes, not used.}
 * @row{nbyte, size_t, [in] How many bytes it has, not used.}
 * @endtable
 *
 * @return 0, as read() at the end of a file.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_CONSOLE_READ_01}: @p console_read() shall return 0:
 *   the console is always at its end.
 *   @traced_from{SRQ_LIBC_STDIO_024}
 *   @traces_to{LLRQ_LIBC_STREAM_CONSOLE_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_READ_01}: @p console_read() shall return 0.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_READ_01}
 *
 * @design
 * 1. Return @p 0. @llrref{LLRQ_LIBC_STREAM_CONSOLE_READ_01}
 *
 * @calls
 * None.
 */
static ssize_t console_read(int fildes, void *buf, size_t nbyte)
{
    (void) fildes;
    (void) buf;
    (void) nbyte;

    return 0;
}

/**
 * @funcname console_write
 *
 * @description
 * Writes bytes for a stream to the console of the partition, with the system
 * call jet_console_write_user().
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor, not used.}
 * @row{buf, const void *, [in] The bytes.}
 * @row{nbyte, size_t, [in] How many there are.}
 * @endtable
 *
 * @return nbyte, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, const int32_t, The result of the system call}
 * @row{result, ssize_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_CONSOLE_WRITE_01}: If the kernel accepts the bytes,
 *   @p console_write() shall write the @p nbyte bytes at @p buf to the console
 *   of the partition and return @p nbyte.
 *   @traced_from{SRQ_LIBC_STDIO_023}
 *   @traces_to{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01,
 *     LLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 * - @hlrid{HLRQ_LIBC_STREAM_CONSOLE_WRITE_02}: If the kernel refuses them,
 *   @p console_write() shall set @p errno to its error number and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01,
 *     LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01}: @p console_write() shall make
 *   the system call @p jet_console_write_user() once with @p buf and @p nbyte.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_WRITE_01,
 *     HLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_WRITE_02}: If the system call returns
 *   @p{EOK}, @p console_write() shall return @p nbyte and leave @p errno as it
 *   is.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_WRITE_01}
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}: If the system call returns
 *   another value, @p console_write() shall set @p errno to this value and
 *   return -1.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 *
 * @design
 * 1. Call @p jet_console_write_user() with the arguments @p buf and @p nbyte,
 *    and store the result in @p error.
 *    @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01}
 * 2. Set @p result to @p{(ssize_t) nbyte}.
 *    @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 * 3. If @p error is not equal to @p{EOK}:
 *    @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}
 *    1. Set @p errno to @p error.
 *    2. Set @p result to @p{-1}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_02},
 *    @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}
 *
 * @calls
 * - jet_console_write_user()
 * - `__errno_location()`
 */
static ssize_t console_write(int fildes, const void *buf, size_t nbyte)
{
    const int32_t error = jet_console_write_user(buf, nbyte);
    ssize_t result = (ssize_t) nbyte;

    (void) fildes;
    if (error != EOK) {
        errno = error;
        result = -1;
    }

    return result;
}

/**
 * @funcname console_seek
 *
 * @description
 * Refuses to move for a stream: the console has no places.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor, not used.}
 * @row{offset, off_t, [in] The offset, not used.}
 * @row{whence, int, [in] What it counts from, not used.}
 * @endtable
 *
 * @return -1 with ESPIPE in errno, as lseek() for the console.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_CONSOLE_SEEK_01}: @p console_seek() shall set
 *   @p errno to @p{ESPIPE} and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_039, SRQ_LIBC_STDIO_040, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_CONSOLE_SEEK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_SEEK_01}: @p console_seek() shall set
 *   @p errno to @p{ESPIPE} and return -1.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_SEEK_01}
 *
 * @design
 * 1. Set @p errno to @p{ESPIPE}. @llrref{LLRQ_LIBC_STREAM_CONSOLE_SEEK_01}
 * 2. Return @p{-1}. @llrref{LLRQ_LIBC_STREAM_CONSOLE_SEEK_01}
 *
 * @calls
 * - `__errno_location()`
 */
static off_t console_seek(int fildes, off_t offset, int whence)
{
    (void) fildes;
    (void) offset;
    (void) whence;
    errno = ESPIPE;

    return -1;
}

/**
 * @funcname __libc_stream_flush
 *
 * @description
 * Writes the bytes that the buffer of a stream holds to its file or to the
 * console, and empties the buffer. What the file does not take is lost: a
 * volume that gets full takes only a part of the bytes.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return How many bytes are lost: 0 if all are written.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{left, size_t, How many bytes are not written yet}
 * @row{bytes, const char *, The first one of them}
 * @row{count, ssize_t, How many a write has taken, or -1}
 * @row{ok, bool, Whether no write has failed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}: If the buffer of @p stream
 *   holds bytes, and its file or the console takes them all,
 *   @p{__libc_stream_flush()} shall write them in their order, empty the buffer
 *   and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_023, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_04}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}: If the buffer holds no
 *   byte that is not written yet, @p{__libc_stream_flush()} shall write nothing
 *   and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_04}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}: If the file or the console
 *   does not take all bytes, @p{__libc_stream_flush()} shall empty the buffer,
 *   set the error indicator of @p stream, leave the error number of the failed
 *   write in @p errno and return how many bytes it has not written.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}: While there are unwritten
 *   bytes and no call has returned 0 or less, @p{__libc_stream_flush()} shall
 *   call @p{write_bytes()} of the @p operations of @p stream with its
 *   @p{fildes}, the first of these bytes and their number, and take as many of
 *   them for written as the call returns.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}: If @p unwritten of
 *   @p stream is 0, @p{__libc_stream_flush()} shall call no function.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}: If a call returns 0 or
 *   less, @p{__libc_stream_flush()} shall set @p error of @p stream to true and
 *   make no further call.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_04}: @p{__libc_stream_flush()}
 *   shall set @p unwritten of @p stream to 0 and return how many bytes are not
 *   written.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 *
 * @design
 * 1. Set @p left to @p{stream->unwritten}.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}
 * 2. Set @p bytes to @p{stream->buffer}.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}
 * 3. Set @p ok to @p{true}. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}
 * 4. While @p ok is true and @p left is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}
 *    1. Call @p{stream->operations->write_bytes()} with the arguments
 *       @p{stream->fildes}, @p bytes and @p left, and store the result in
 *       @p count.
 *    2. Set @p ok to @p{count > 0}.
 *    3. If @p ok is true:
 *       1. Set @p bytes to the address of @p{bytes[count]}.
 *       2. Subtract @p{(size_t) count} from @p left.
 * 5. If @p ok is false: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 *    1. Set @p{stream->error} to @p{true}.
 * 6. Set @p{stream->unwritten} to @p{0U}.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_04}
 * 7. Return @p left. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_04}
 *
 * @calls
 * - stream->operations->write_bytes() (indirect)
 */
size_t __libc_stream_flush(FILE *stream)
{
    size_t left = stream->unwritten;
    const char *bytes = stream->buffer;
    ssize_t count;
    bool ok = true;

    /* If its volume gets full, a file takes only a part of the bytes. */
    while (ok && (left > 0U)) {
        count = stream->operations->write_bytes(stream->fildes, bytes, left);
        ok = count > 0;
        if (ok) {
            bytes = &bytes[count];
            left -= (size_t) count;
        }
    }
    if (!ok) {
        stream->error = true;
    }
    stream->unwritten = 0U;

    return left;
}

/**
 * @funcname go_back
 *
 * @description
 * Gives back what a stream has read ahead: moves the offset of its file back
 * behind the last byte that somebody has read from the stream.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return Whether the offset is there now.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_GO_BACK_01}: If @p stream has read nothing ahead,
 *   @p go_back() shall return true and leave the file as it is.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_039}
 *   @traces_to{LLRQ_LIBC_STREAM_GO_BACK_01}
 * - @hlrid{HLRQ_LIBC_STREAM_GO_BACK_02}: If @p stream has read bytes ahead, and
 *   the offset of its descriptor can be moved, @p go_back() shall move it back
 *   by the number of these bytes, drop them and return true.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM_GO_BACK_02, LLRQ_LIBC_STREAM_GO_BACK_03}
 * - @hlrid{HLRQ_LIBC_STREAM_GO_BACK_03}: If the offset cannot be moved,
 *   @p go_back() shall set the error indicator of @p stream, leave the error
 *   number in @p errno, keep the bytes and return false.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_GO_BACK_02, LLRQ_LIBC_STREAM_GO_BACK_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_GO_BACK_01}: If @p unread of @p stream is 0,
 *   @p go_back() shall return true without calling a function.
 *   @traced_from{HLRQ_LIBC_STREAM_GO_BACK_01}
 * - @llrid{LLRQ_LIBC_STREAM_GO_BACK_02}: If @p unread is greater than 0,
 *   @p go_back() shall call @p seek() of the @p operations of @p stream once
 *   with its @p{fildes}, the negative of @p unread and @p{SEEK_CUR}.
 *   @traced_from{HLRQ_LIBC_STREAM_GO_BACK_02, HLRQ_LIBC_STREAM_GO_BACK_03}
 * - @llrid{LLRQ_LIBC_STREAM_GO_BACK_03}: If @p seek() returns no negative
 *   number, @p go_back() shall set @p unread to 0 and return true.
 *   @traced_from{HLRQ_LIBC_STREAM_GO_BACK_02}
 * - @llrid{LLRQ_LIBC_STREAM_GO_BACK_04}: If @p seek() returns a negative
 *   number, @p go_back() shall set @p error of @p stream to true and return
 *   false.
 *   @traced_from{HLRQ_LIBC_STREAM_GO_BACK_03}
 *
 * @design
 * 1. Set @p ok to @p{true}. @llrref{LLRQ_LIBC_STREAM_GO_BACK_01}
 * 2. If @p{stream->unread} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STREAM_GO_BACK_02},
 *    @llrref{LLRQ_LIBC_STREAM_GO_BACK_03}, @llrref{LLRQ_LIBC_STREAM_GO_BACK_04}
 *    1. Call @p{stream->operations->seek()} with the arguments
 *       @p{stream->fildes}, @p{-(off_t) stream->unread} and @p{SEEK_CUR}, and
 *       set @p ok to whether the result is greater than or equal to @p{0}.
 *       @llrref{LLRQ_LIBC_STREAM_GO_BACK_02}
 *    2. If @p ok is true: @llrref{LLRQ_LIBC_STREAM_GO_BACK_03}
 *       1. Set @p{stream->unread} to @p{0U}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_STREAM_GO_BACK_04}
 *       1. Set @p{stream->error} to @p{true}.
 * 3. Return @p ok. @llrref{LLRQ_LIBC_STREAM_GO_BACK_01},
 *    @llrref{LLRQ_LIBC_STREAM_GO_BACK_03}, @llrref{LLRQ_LIBC_STREAM_GO_BACK_04}
 *
 * @calls
 * - stream->operations->seek() (indirect)
 */
static bool go_back(FILE *stream)
{
    bool ok = true;

    if (stream->unread > 0U) {
        ok = stream->operations->seek(stream->fildes,
                                      -(off_t) stream->unread, SEEK_CUR) >= 0;
        if (ok) {
            stream->unread = 0U;
        } else {
            stream->error = true;
        }
    }

    return ok;
}

/**
 * @funcname __libc_stream_sync
 *
 * @description
 * Brings a stream and its file to the same place: writes what is in the buffer,
 * or gives back what has been read ahead. So whoever uses the descriptor goes
 * on where the stream is.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return Whether nothing is lost and the offset is right.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{lost, const size_t, How many bytes could not be written}
 * @row{is_back, const bool, Whether the offset is right}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01}: If all bytes in the buffer
 *   of @p stream can be written, or given back, or if there are none,
 *   @p{__libc_stream_sync()} shall do this, which leaves the offset of the file
 *   at the position of @p{stream}, and return true.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_02}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_02}: If they can not,
 *   @p{__libc_stream_sync()} shall set the error indicator of @p stream, leave
 *   the error number in @p errno and return false.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01}: @p{__libc_stream_sync()}
 *   shall call @p{__libc_stream_flush()} and then @p go_back() once each with
 *   @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_02}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_02}: If
 *   @p{__libc_stream_flush()} returns 0 and @p go_back() true,
 *   @p{__libc_stream_sync()} shall return true.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_03}: If
 *   @p{__libc_stream_flush()} returns more than 0 or @p go_back() false,
 *   @p{__libc_stream_sync()} shall return false.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_02}
 *
 * @design
 * 1. Call @p{__libc_stream_flush()} with the argument @p{stream}, and store the
 *    result in @p lost. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01}
 * 2. Call @p go_back() with the argument @p{stream}, and store the result in
 *    @p is_back. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_01}
 * 3. Return whether @p lost is equal to @p{0U} and @p is_back is true.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_02},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_SYNC_03}
 *
 * @calls
 * - `__libc_stream_flush()`
 * - go_back()
 */
bool __libc_stream_sync(FILE *stream)
{
    const size_t lost = __libc_stream_flush(stream);
    const bool is_back = go_back(stream);

    return (lost == 0U) && is_back;
}

/**
 * @funcname begin_output
 *
 * @description
 * Prepares a stream for output. What it has read ahead is given back: output
 * behind input goes behind the last byte that somebody has read. The standard
 * wants the application to call fseek() between them, but here it may leave
 * that out.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return Whether the stream can take bytes.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_BEGIN_OUTPUT_01}: If @p stream is open for writing,
 *   and what it has read ahead can be given back, @p begin_output() shall do
 *   this and return true.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_01}
 * - @hlrid{HLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}: If @p stream is not open for
 *   writing, as @p{stdin} at the start, @p begin_output() shall set its error
 *   indicator, set @p errno to @p{EBADF} and return false.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}
 * - @hlrid{HLRQ_LIBC_STREAM_BEGIN_OUTPUT_03}: If what it has read ahead cannot
 *   be given back, @p begin_output() shall set its error indicator, leave the
 *   error number in @p errno and return false.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_01}: If @p writable of @p stream is
 *   true, @p begin_output() shall call @p go_back() once with @p stream and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_STREAM_BEGIN_OUTPUT_01,
 *     HLRQ_LIBC_STREAM_BEGIN_OUTPUT_03}
 * - @llrid{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}: If @p writable is false,
 *   @p begin_output() shall set @p error of @p stream to true and @p errno to
 *   @p{EBADF}, and return false.
 *   @traced_from{HLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}
 *
 * @design
 * 1. Set @p ok to @p{stream->writable}.
 *    @llrref{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_01},
 *    @llrref{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}
 * 2. If @p ok is true: @llrref{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_01}
 *    1. Call @p go_back() with the argument @p{stream}, and store the result in
 *       @p ok.
 * 3. Otherwise: @llrref{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}
 *    1. Set @p{stream->error} to @p{true}.
 *    2. Set @p errno to @p{EBADF}.
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_01},
 *    @llrref{LLRQ_LIBC_STREAM_BEGIN_OUTPUT_02}
 *
 * @calls
 * - go_back()
 * - `__errno_location()`
 */
static bool begin_output(FILE *stream)
{
    bool ok = stream->writable;

    if (ok) {
        ok = go_back(stream);
    } else {
        stream->error = true;
        errno = EBADF;
    }

    return ok;
}

/**
 * @funcname is_due
 *
 * @description
 * Tells whether a stream has to write its buffer now.
 *
 * @params
 * @table
 * @row{stream, const FILE *, [in] The stream; the caller is in its critical
 *   section.}
 * @row{last, char, [in] The last byte in the buffer.}
 * @endtable
 *
 * @return Whether it has to.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_IS_DUE_01}: If the buffer of @p stream is full, or
 *   @p stream is line buffered and @p last is a newline, @p is_due() shall
 *   return true.
 *   @traced_from{SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM_IS_DUE_01}
 * - @hlrid{HLRQ_LIBC_STREAM_IS_DUE_02}: If the buffer has room, and @p stream
 *   is not line buffered or @p last is no newline, @p is_due() shall return
 *   false.
 *   @traced_from{SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM_IS_DUE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_IS_DUE_01}: If @p unwritten of @p stream is equal
 *   to its @p{size}, or its @p mode is @p{_IOLBF} and @p last is @p{'\n'},
 *   @p is_due() shall return true.
 *   @traced_from{HLRQ_LIBC_STREAM_IS_DUE_01}
 * - @llrid{LLRQ_LIBC_STREAM_IS_DUE_02}: If @p unwritten is not equal to
 *   @p{size}, and @p mode is not @p{_IOLBF} or @p last is not @p{'\n'},
 *   @p is_due() shall return false.
 *   @traced_from{HLRQ_LIBC_STREAM_IS_DUE_02}
 *
 * @design
 * 1. Return whether @p{stream->unwritten} is equal to @p{stream->size}, or
 *    @p{stream->mode} is equal to @p{_IOLBF} and @p last is equal to @p{'\n'}.
 *    @llrref{LLRQ_LIBC_STREAM_IS_DUE_01}, @llrref{LLRQ_LIBC_STREAM_IS_DUE_02}
 *
 * @calls
 * None.
 */
static bool is_due(const FILE *stream, char last)
{
    return (stream->unwritten == stream->size) ||
           ((stream->mode == _IOLBF) && (last == '\n'));
}

/**
 * @funcname __libc_stream_put
 *
 * @description
 * Writes a byte to a stream: into its buffer, which is written to the file if
 * it is full then, and, if the stream is line buffered, behind a newline.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @return Whether the byte is in the buffer or in the file.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}: If @p stream can take bytes,
 *   and @p c neither fills its buffer nor is a newline in a line buffered
 *   stream, @p{__libc_stream_put()} shall keep @p c in the buffer behind the
 *   bytes that are there, and return true.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}: If @p c fills the buffer, or
 *   is a newline in a line buffered stream, and the file or the console takes
 *   all bytes of the buffer, @p{__libc_stream_put()} shall write them with @p c
 *   at their end, and return true.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}: If it does not take them
 *   all, @p{__libc_stream_put()} shall return false: the others are lost, the
 *   error indicator of @p stream is set, and the error number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}: If @p stream cannot take
 *   bytes, since it is not open for writing, or what it has read ahead cannot
 *   be given back, @p{__libc_stream_put()} shall return false, and the error
 *   indicator of @p stream and @p errno tell the reason.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}: If @p begin_output() returns
 *   true for @p{stream}, @p{__libc_stream_put()} shall store @p c in the
 *   element @p unwritten of its @p{buffer}, and increment @p unwritten.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}: If @p is_due() then returns
 *   true for @p stream and @p{c}, @p{__libc_stream_put()} shall call
 *   @p{__libc_stream_flush()} once with @p stream and return whether the result
 *   is 0.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}: If @p is_due() returns
 *   false, @p{__libc_stream_put()} shall return true.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}: If @p begin_output() returns
 *   false, @p{__libc_stream_put()} shall return false and leave the buffer as
 *   it is.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}
 *
 * @design
 * 1. Call @p begin_output() with the argument @p{stream}, and store the result
 *    in @p ok. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}
 * 2. If @p ok is true: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 *    1. Set @p{stream->buffer[stream->unwritten]} to @p c.
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}
 *    2. Increment @p{stream->unwritten}.
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}
 *    3. If @p{is_due(stream, c)} is true:
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}
 *       1. Call @p{__libc_stream_flush()} with the argument @p{stream}, and set
 *          @p ok to whether the result is equal to @p{0U}.
 * 3. Return @p ok. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}
 *
 * @calls
 * - begin_output()
 * - is_due()
 * - `__libc_stream_flush()`
 */
bool __libc_stream_put(FILE *stream, char c)
{
    bool ok = begin_output(stream);

    if (ok) {
        stream->buffer[stream->unwritten] = c;
        stream->unwritten++;
        if (is_due(stream, c)) {
            ok = __libc_stream_flush(stream) == 0U;
        }
    }

    return ok;
}

/**
 * @funcname part_of
 *
 * @description
 * Tells how many of several bytes go into the buffer of a stream before it has
 * to be written.
 *
 * @params
 * @table
 * @row{stream, const FILE *, [in] The stream; the caller is in its critical
 *   section.}
 * @row{bytes, const char *, [in] The bytes.}
 * @row{size, size_t, [in] How many there are: at least one.}
 * @endtable
 *
 * @return Their number, at least 1: the buffer always has room for one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{most, size_t, How many the buffer has room for, or size if this is less}
 * @row{part, size_t, The number}
 * @row{is_over, bool, Whether the last one of them is a newline}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_PART_OF_01}: If @p stream is not line buffered, or
 *   there is no newline among the bytes at @p bytes that the buffer has room
 *   for, @p part_of() shall return the number of these bytes: @p size at most.
 *   @traced_from{SRQ_LIBC_STDIO_015, SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM_PART_OF_01, LLRQ_LIBC_STREAM_PART_OF_02,
 *     LLRQ_LIBC_STREAM_PART_OF_03}
 * - @hlrid{HLRQ_LIBC_STREAM_PART_OF_02}: If @p stream is line buffered and
 *   there is a newline among them, @p part_of() shall return the number of the
 *   bytes up to the first newline, with it.
 *   @traced_from{SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM_PART_OF_01, LLRQ_LIBC_STREAM_PART_OF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_PART_OF_01}: @p part_of() shall take the smaller
 *   one of @p size and the difference of @p size and @p unwritten of @p stream
 *   for the greatest number.
 *   @traced_from{HLRQ_LIBC_STREAM_PART_OF_01, HLRQ_LIBC_STREAM_PART_OF_02}
 * - @llrid{LLRQ_LIBC_STREAM_PART_OF_02}: If @p mode of @p stream is not
 *   @p{_IOLBF}, @p part_of() shall return the greatest number.
 *   @traced_from{HLRQ_LIBC_STREAM_PART_OF_01}
 * - @llrid{LLRQ_LIBC_STREAM_PART_OF_03}: If @p mode is @p{_IOLBF}, @p part_of()
 *   shall count the bytes at @p bytes from the first one on, up to the greatest
 *   number or to the first @p{'\n'}, with it, and return their number.
 *   @traced_from{HLRQ_LIBC_STREAM_PART_OF_01, HLRQ_LIBC_STREAM_PART_OF_02}
 *
 * @design
 * 1. Set @p most to @p{stream->size - stream->unwritten}.
 *    @llrref{LLRQ_LIBC_STREAM_PART_OF_01}
 * 2. Set @p part to @p{0U}. @llrref{LLRQ_LIBC_STREAM_PART_OF_03}
 * 3. Set @p is_over to @p{false}. @llrref{LLRQ_LIBC_STREAM_PART_OF_03}
 * 4. If @p size is less than @p most: @llrref{LLRQ_LIBC_STREAM_PART_OF_01}
 *    1. Set @p most to @p size.
 * 5. If @p{stream->mode} is equal to @p{_IOLBF}:
 *    @llrref{LLRQ_LIBC_STREAM_PART_OF_03}
 *    1. While @p part is less than @p most and @p is_over is false:
 *       1. Set @p is_over to @p{bytes[part] == '\n'}.
 *       2. Increment @p part.
 * 6. Otherwise: @llrref{LLRQ_LIBC_STREAM_PART_OF_02}
 *    1. Set @p part to @p most.
 * 7. Return @p part. @llrref{LLRQ_LIBC_STREAM_PART_OF_02},
 *    @llrref{LLRQ_LIBC_STREAM_PART_OF_03}
 *
 * @calls
 * None.
 */
static size_t part_of(const FILE *stream, const char *bytes, size_t size)
{
    size_t most = stream->size - stream->unwritten;
    size_t part = 0U;
    bool is_over = false;

    if (size < most) {
        most = size;
    }
    if (stream->mode == _IOLBF) {
        /* Up to the first newline, with it. */
        while ((part < most) && !is_over) {
            is_over = bytes[part] == '\n';
            part++;
        }
    } else {
        part = most;
    }

    return part;
}

/**
 * @funcname __libc_stream_write
 *
 * @description
 * Writes several bytes to a stream: into its buffer, which is written to the
 * file each time that it is full, and, if the stream is line buffered, behind
 * each newline.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{bytes, const char *, [in] The bytes.}
 * @row{size, size_t, [in] How many there are.}
 * @endtable
 *
 * @return How many of them are in the file or in the buffer: fewer than size
 *         only after an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{done, size_t, How many bytes the stream has taken}
 * @row{lost, size_t, How many a failed write has lost}
 * @row{part, size_t, How many go into the buffer at once}
 * @row{ok, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01}: If @p stream can take
 *   bytes, and no write fails, @p{__libc_stream_write()} shall take the @p size
 *   bytes at @p bytes in their order and return @p size.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_015,
 *     SRQ_LIBC_STDIO_017, SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_06}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02}: If @p size is 0,
 *   @p{__libc_stream_write()} shall return 0 and leave @p stream as it is.
 *   @traced_from{SRQ_LIBC_STDIO_014}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03}: If @p stream cannot take
 *   bytes, since it is not open for writing, or what it has read ahead cannot
 *   be given back, @p{__libc_stream_write()} shall return 0, and the error
 *   indicator of @p stream and @p errno tell the reason.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_015,
 *     SRQ_LIBC_STDIO_017, SRQ_LIBC_STDIO_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_05}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04}: If a write fails,
 *   @p{__libc_stream_write()} shall take no more bytes and return how many of
 *   those at @p bytes the file has: the others are lost, the error indicator of
 *   @p stream is set, and the error number is in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_015,
 *     SRQ_LIBC_STDIO_017, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01}: If @p size is greater than
 *   0, @p{__libc_stream_write()} shall call @p begin_output() once with
 *   @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02}: If @p begin_output()
 *   returns true, @p{__libc_stream_write()} shall copy bytes behind the
 *   unwritten ones in the @p buffer of @p{stream}, each time as many as
 *   @p part_of() tells for the rest of them, and add their number to
 *   @p{unwritten}, until all are copied or @p{__libc_stream_flush()} returns
 *   more than 0.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03}: After each of these
 *   copies, if @p is_due() returns true for @p stream and the last byte copied,
 *   @p{__libc_stream_write()} shall call @p{__libc_stream_flush()} once with
 *   @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04}: If
 *   @p{__libc_stream_flush()} returns more than 0, @p{__libc_stream_write()}
 *   shall return the number of bytes copied less this number, or 0 if this
 *   number is not less than the other one.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_05}: If @p begin_output()
 *   returns false, @p{__libc_stream_write()} shall return 0 without copying a
 *   byte.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_06}: If @p begin_output()
 *   returns true, and no call of @p{__libc_stream_flush()} more than 0,
 *   @p{__libc_stream_write()} shall return @p size.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}: If @p size is 0,
 *   @p{__libc_stream_write()} shall return 0 without calling a function.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02}
 *
 * @design
 * 1. Set @p done to @p{0U}. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02}
 * 2. Set @p lost to @p{0U}. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_06}
 * 3. Set @p ok to @p{true}. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}
 * 4. If @p size is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}
 *    1. Call @p begin_output() with the argument @p{stream}, and store the
 *       result in @p ok.
 * 5. While @p ok is true and @p done is less than @p size:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_05},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}
 *    1. Call @p part_of() with the arguments @p{stream}, the address of
 *       @p{bytes[done]} and @p{size - done}, and store the result in @p part.
 *    2. Call @p memcpy() with the addresses of
 *       @p{stream->buffer[stream->unwritten]} and @p{bytes[done]} and the
 *       argument @p{part}, and discard the result.
 *    3. Add @p part to @p{stream->unwritten}.
 *    4. Add @p part to @p done.
 *    5. If @p{is_due(stream, bytes[done - 1U])} is true:
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_03}
 *       1. Call @p{__libc_stream_flush()} with the argument @p{stream}, and
 *          store the result in @p lost.
 *       2. Set @p ok to @p{lost == 0U}.
 * 6. If @p lost is less than @p done:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_06}
 *    1. Subtract @p lost from @p done.
 * 7. Otherwise: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_05},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}
 *    1. Set @p done to @p{0U}.
 * 8. Return @p done. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_04},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_05},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_06},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_07}
 *
 * @calls
 * - begin_output()
 * - part_of()
 * - memcpy()
 * - is_due()
 * - `__libc_stream_flush()`
 */
size_t __libc_stream_write(FILE *stream, const char *bytes, size_t size)
{
    size_t done = 0U;
    size_t lost = 0U;
    size_t part;
    bool ok = true;

    if (size > 0U) {
        ok = begin_output(stream);
    }
    while (ok && (done < size)) {
        part = part_of(stream, &bytes[done], size - done);
        (void) memcpy(&stream->buffer[stream->unwritten], &bytes[done], part);
        stream->unwritten += part;
        done += part;
        if (is_due(stream, bytes[done - 1U])) {
            lost = __libc_stream_flush(stream);
            ok = lost == 0U;
        }
    }
    if (lost < done) {
        done -= lost;
    } else {
        /* Bytes of earlier calls are lost, too. */
        done = 0U;
    }

    return done;
}

/**
 * @funcname __libc_stream_text
 *
 * @description
 * Writes a string, without its null byte, to a stream.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return Whether all its bytes are in the file or in the buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, const size_t, The length of the string}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}: If @p stream takes every
 *   byte of @p s before its null byte, @p{__libc_stream_text()} shall write
 *   them in their order and return true.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_017}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}: If @p stream does not take
 *   them all, @p{__libc_stream_text()} shall return false, and the error
 *   indicator of @p stream and @p errno tell the reason.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_017,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}: @p{__libc_stream_text()}
 *   shall call @p strlen() once with @p s and @p{__libc_stream_write()} once
 *   with @p{stream}, @p s and the length.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}: If
 *   @p{__libc_stream_write()} returns the length, @p{__libc_stream_text()}
 *   shall return true.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_03}: If
 *   @p{__libc_stream_write()} returns another number, @p{__libc_stream_text()}
 *   shall return false.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p{s}, and store the result in @p size.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}
 * 2. Call @p{__libc_stream_write()} with the arguments @p{stream}, @p s and
 *    @p{size}, and return whether the result is equal to @p size.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_03}
 *
 * @calls
 * - strlen()
 * - `__libc_stream_write()`
 */
bool __libc_stream_text(FILE *stream, const char *s)
{
    const size_t size = strlen(s);

    return __libc_stream_write(stream, s, size) == size;
}

/**
 * @funcname __libc_stream_end
 *
 * @description
 * Ends a call of an output function: writes what an unbuffered stream holds, so
 * that the bytes of the call are written at once and before it returns, and
 * leaves the critical section of the stream, in which the call was from its
 * start.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return How many bytes an unbuffered stream has lost: 0 if all are written.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{lost, size_t, The number of bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01}: If @p stream is unbuffered,
 *   as @p{stdout} and @p{stderr} are at the start, @p{__libc_stream_end()}
 *   shall write the bytes of its buffer as @p{__libc_stream_flush()} does, let
 *   other threads use @p{stream}, and return how many bytes are lost.
 *   @traced_from{SRQ_LIBC_STDIO_018, SRQ_LIBC_STDIO_023, SRQ_LIBC_STDIO_025,
 *     SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_END_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_END_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_END_02}: If @p stream is line or
 *   fully buffered, @p{__libc_stream_end()} shall keep the bytes of its buffer,
 *   let other threads use @p stream and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_018, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_END_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_END_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_01}: If and only if @p mode of
 *   @p stream is @p{_IONBF}, @p{__libc_stream_end()} shall call
 *   @p{__libc_stream_flush()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_02}: @p{__libc_stream_end()}
 *   shall then call @p msection_leave() once with the @p lock of @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_END_02}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}: If @p{__libc_stream_end()}
 *   has called @p{__libc_stream_flush()}, it shall return the result.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_04}: If @p{__libc_stream_end()}
 *   has not called @p{__libc_stream_flush()}, it shall return 0.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_02}
 *
 * @design
 * 1. Set @p lost to @p{0U}. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_04}
 * 2. If @p{stream->mode} is equal to @p{_IONBF}:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}
 *    1. Call @p{__libc_stream_flush()} with the argument @p{stream}, and store
 *       the result in @p lost.
 * 3. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_02}
 * 4. Return @p lost. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_03},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_04}
 *
 * @calls
 * - `__libc_stream_flush()`
 * - msection_leave()
 */
size_t __libc_stream_end(FILE *stream)
{
    size_t lost = 0U;

    if (stream->mode == _IONBF) {
        lost = __libc_stream_flush(stream);
    }
    msection_leave(&stream->lock);

    return lost;
}

void __libc_stream_emit(char c, void *data)
{
    stream_out_t *out = data;

    if (!out->failed) {
        out->failed = !__libc_stream_put(out->stream, c);
    }
}
