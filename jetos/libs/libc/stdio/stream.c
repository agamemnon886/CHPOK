/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * of the libraries.
 */

/**
 * @file
 * The streams of libc (stdin, and stdout and stderr, which write to the
 * console) and the functions with which the output functions write to them.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <core/syscall.h>
#include <msection.h>
#include "stream.h"

/*
 * MISRA C:2025 Rule 5.10, Rule 21.2 and Rule 11.5 deviation (this file): the
 * three streams and the functions that the other files of the C library
 * call have names reserved for the implementation (__libc_); the output
 * function of vfprintf() gets its output as a pointer to void, which points
 * to a stream_out_t.
 */

/* The standard input stream: open for reading only. */
FILE __libc_stdin = {
    .buffer = __libc_stdin.own,
    .size = BUFSIZ,
    .pos = 0U,
    .mode = _IONBF,
    .writable = false,
    .error = false,
    .lock = STDIO_STREAM_LOCK_INIT
};

/* The standard output stream: the console, unbuffered at the start. */
FILE __libc_stdout = {
    .buffer = __libc_stdout.own,
    .size = BUFSIZ,
    .pos = 0U,
    .mode = _IONBF,
    .writable = true,
    .error = false,
    .lock = STDIO_STREAM_LOCK_INIT
};

/* The standard error stream: the console, unbuffered at the start. */
FILE __libc_stderr = {
    .buffer = __libc_stderr.own,
    .size = BUFSIZ,
    .pos = 0U,
    .mode = _IONBF,
    .writable = true,
    .error = false,
    .lock = STDIO_STREAM_LOCK_INIT
};

/**
 * @funcname console_write
 *
 * @description
 * Writes bytes to the console of the partition, with the system call
 * @p{POK_SYSCALL_CONSWRITE}.
 *
 * @params
 * @table
 * @row{bytes, const char *, [in] The bytes.}
 * @row{size, size_t, [in] Their number.}
 * @endtable
 *
 * @return @p true if the kernel wrote them, @p false if it refused them.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result of the system call}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_CONSOLE_WRITE_01}: If the kernel accepts the bytes,
 *   @p console_write() shall write the @p size bytes at @p bytes to the console
 *   of the partition and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_023}
 *   @traces_to{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01,
 *     LLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 * - @hlrid{HLRQ_LIBC_STREAM_CONSOLE_WRITE_02}: If the kernel refuses them,
 *   @p console_write() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_023}
 *   @traces_to{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01,
 *     LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01}: @p console_write() shall make
 *   the system call @p{POK_SYSCALL_CONSWRITE} once with @p bytes and @p size,
 *   as @p{uintptr_t}.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_WRITE_01,
 *     HLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_WRITE_02}: If the system call returns
 *   @p{EOK}, @p console_write() shall return @p true.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_WRITE_01}
 * - @llrid{LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}: If the system call returns
 *   another value, @p console_write() shall return @p false.
 *   @traced_from{HLRQ_LIBC_STREAM_CONSOLE_WRITE_02}
 *
 * @design
 * 1. Use the macro @p pok_syscall2() with the arguments
 *    @p{POK_SYSCALL_CONSWRITE}, @p{(uintptr_t)bytes} and @p{(uintptr_t)size},
 *    and store the result in @p ret. @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_01}
 * 2. Return @p{ret == EOK}.
 *    @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_02},
 *    @llrref{LLRQ_LIBC_STREAM_CONSOLE_WRITE_03}
 *
 * @calls
 * - lja_do_syscall()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
 * integers; the kernel converts the address back to a pointer.
 */
static bool console_write(const char *bytes, size_t size)
{
    int32_t ret = pok_syscall2(POK_SYSCALL_CONSWRITE, (uintptr_t) bytes,
                                 (uintptr_t) size);

    return ret == EOK;
}

/**
 * @funcname __libc_stream_flush
 *
 * @description
 * Writes the bytes that the buffer of an output stream holds to the console,
 * and empties the buffer.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller holds its lock.}
 * @endtable
 *
 * @return @p true if nothing was to be written or the bytes were written,
 * @p false if the console refused them.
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
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}: If the buffer of @p stream
 *   holds bytes and the console accepts them, @p{__libc_stream_flush()} shall
 *   write them to the console, empty the buffer and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_023}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}: If the buffer of @p stream
 *   holds no byte, @p{__libc_stream_flush()} shall write nothing and return
 *   @p true.
 *   @traced_from{SRQ_LIBC_STDIO_016}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}: If the buffer of @p stream
 *   holds bytes and the console refuses them, @p{__libc_stream_flush()} shall
 *   empty the buffer, set the error indicator of @p stream, set @p errno to
 *   @p{EIO} and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}: If @p{stream->pos} is
 *   greater than 0, @p{__libc_stream_flush()} shall call @p console_write()
 *   once with @p{stream->buffer} and @p{stream->pos}, and set @p{stream->pos}
 *   to 0.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}: If @p console_write()
 *   returns @p false, @p{__libc_stream_flush()} shall set @p{stream->error} to
 *   @p true and @p errno to @p{EIO}.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}: @p{__libc_stream_flush()}
 *   shall return @p false if @p console_write() returned @p false, and @p true
 *   if not or if @p{stream->pos} was 0.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 *
 * @design
 * 1. Set @p ok to @p true. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 * 2. If @p{stream->pos} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}
 *    1. Call @p console_write() with the arguments @p{stream->buffer} and
 *       @p{stream->pos}, and store the result in @p ok.
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}
 *    2. Set @p{stream->pos} to @p{0U}.
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_01}
 *    3. If @p ok is @p false: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_02}
 *       1. Set @p{stream->error} to @p true.
 *       2. Set @p errno to @p{EIO}.
 * 3. Return @p ok. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_FLUSH_03}
 *
 * @calls
 * - console_write()
 * - `__errno_location()`
 */
bool __libc_stream_flush(FILE *stream)
{
    bool ok = true;

    if (stream->pos > 0U) {
        ok = console_write(stream->buffer, stream->pos);
        stream->pos = 0U;
        if (!ok) {
            stream->error = true;
            errno = EIO;
        }
    }
    return ok;
}

/**
 * @funcname __libc_stream_put
 *
 * @description
 * Writes a byte to a stream: into its buffer, which is flushed first if it is
 * full, and after a newline if the stream is line buffered; a stream that is
 * not an output stream refuses it.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller holds its lock.}
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @return @p true if the byte is written, @p false if not.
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
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}: If @p stream is not an
 *   output stream (@p{stdin}), @p{__libc_stream_put()} shall set its error
 *   indicator, set @p errno to @p{EBADF} and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}: If @p stream is an output
 *   stream, @p{__libc_stream_put()} shall store @p c after the bytes in its
 *   buffer, flushing the buffer first, as @p{__libc_stream_flush()} does, if it
 *   is full, and flushing it after @p c if the stream is line buffered and @p c
 *   is a newline, and return @p true if those flushes succeed.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_016, SRQ_LIBC_STDIO_018}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_06}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}: If @p stream is an output
 *   stream and a flush fails, @p{__libc_stream_put()} shall return @p false,
 *   the flush having set the error indicator and @p errno, and store @p c only
 *   if the flush failed after it.
 *   @traced_from{SRQ_LIBC_STDIO_010, SRQ_LIBC_STDIO_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}: If @p{stream->writable} is
 *   @p false, @p{__libc_stream_put()} shall set @p{stream->error} to @p true,
 *   set @p errno to @p{EBADF} and return @p false.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}: If and only if
 *   @p{stream->writable} is @p true and @p{stream->pos} is @p{stream->size},
 *   @p{__libc_stream_put()} shall call @p{__libc_stream_flush()} once with
 *   @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}: If @p{stream->writable} is
 *   @p true and that call is not made or returns @p true,
 *   @p{__libc_stream_put()} shall set @p{stream->buffer[stream->pos]} to @p c
 *   and increment @p{stream->pos}.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}: If @p c is then stored,
 *   @p{stream->mode} is @p{_IOLBF} and @p c is @p{'\n'},
 *   @p{__libc_stream_put()} shall call @p{__libc_stream_flush()} once with
 *   @p stream and return its result.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_05}: If
 *   @p{__libc_stream_flush()}, called before storing @p c, returns @p false,
 *   @p{__libc_stream_put()} shall return @p false.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_06}: If @p c is stored and
 *   @p{stream->mode} is not @p{_IOLBF} or @p c is not @p{'\n'},
 *   @p{__libc_stream_put()} shall return @p true.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02}
 *
 * @design
 * 1. Set @p ok to @p{stream->writable}.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_06}
 * 2. If @p ok is @p false: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01}
 *    1. Set @p{stream->error} to @p true.
 *    2. Set @p errno to @p{EBADF}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_05},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_06}
 *    1. If @p{stream->pos} is equal to @p{stream->size}:
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02},
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_05}
 *       1. Call @p{__libc_stream_flush()} with the argument @p stream, and
 *          store the result in @p ok.
 *    2. If @p ok is @p true: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03},
 *       @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}
 *       1. Set @p{stream->buffer[stream->pos]} to @p c.
 *          @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 *       2. Increment @p{stream->pos}.
 *          @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_03}
 *       3. If @p{stream->mode} is equal to @p{_IOLBF} and @p c is equal to
 *          @p{'\n'}: @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04}
 *          1. Call @p{__libc_stream_flush()} with the argument @p stream, and
 *             store the result in @p ok.
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_04},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_05},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_PUT_06}
 *
 * @calls
 * - `__errno_location()`
 * - `__libc_stream_flush()`
 */
bool __libc_stream_put(FILE *stream, char c)
{
    bool ok = stream->writable;

    if (!ok) {
        stream->error = true;
        errno = EBADF;
    } else {
        if (stream->pos == stream->size) {
            ok = __libc_stream_flush(stream);
        }
        if (ok) {
            stream->buffer[stream->pos] = c;
            stream->pos++;
            if ((stream->mode == _IOLBF) && (c == '\n')) {
                ok = __libc_stream_flush(stream);
            }
        }
    }
    return ok;
}

/**
 * @funcname __libc_stream_text
 *
 * @description
 * Writes the bytes of a string, without its null byte, to a stream, until one
 * of them is refused.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller holds its lock.}
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return @p true if every byte is written, @p false if one is refused.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{ok, bool, Whether the bytes are written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}: If @p{__libc_stream_put()}
 *   writes every byte of @p s before its null byte, @p{__libc_stream_text()}
 *   shall have written them all, in their order, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_017}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}: If @p{__libc_stream_put()}
 *   refuses a byte of @p s, @p{__libc_stream_text()} shall write none of the
 *   bytes after it and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_013, SRQ_LIBC_STDIO_014, SRQ_LIBC_STDIO_017}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}: @p{__libc_stream_text()}
 *   shall call @p{__libc_stream_put()} once for each byte of @p s, from the
 *   first, while the byte is not @p{'\0'} and the calls return @p true.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}: @p{__libc_stream_text()}
 *   shall return @p false if a call returned @p false, and @p true if not.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}
 * 2. Set @p ok to @p true. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 * 3. While @p ok is @p true and @p{s[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_01}
 *    1. Call @p{__libc_stream_put()} with the arguments @p stream and @p{s[i]},
 *       and store the result in @p ok.
 *    2. Increment @p i.
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_TEXT_02}
 *
 * @calls
 * - `__libc_stream_put()`
 */
bool __libc_stream_text(FILE *stream, const char *s)
{
    size_t i = 0U;
    bool ok = true;

    while (ok && (s[i] != '\0')) {
        ok = __libc_stream_put(stream, s[i]);
        i++;
    }
    return ok;
}

/**
 * @funcname __libc_stream_end
 *
 * @description
 * Ends a call of an output function on a stream: flushes an unbuffered stream,
 * so that the bytes of the call are written before it returns, and releases the
 * lock of the stream, which the call held from its start.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream, whose lock the caller holds.}
 * @endtable
 *
 * @return @p true if the flush succeeded or none was needed, @p false if not.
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
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01}: If @p stream is unbuffered
 *   (as @p{stdout} and @p{stderr} are when the partition starts),
 *   @p{__libc_stream_end()} shall flush its buffer as @p{__libc_stream_flush()}
 *   does, release its lock and return the result of the flush.
 *   @traced_from{SRQ_LIBC_STDIO_023, SRQ_LIBC_STDIO_025, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_END_01,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_END_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_END_02}: If @p stream is line or
 *   fully buffered, @p{__libc_stream_end()} shall keep the bytes of its buffer,
 *   release its lock and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_018, SRQ_LIBC_STDIO_026}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_END_02,
 *     LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_01}: If and only if
 *   @p{stream->mode} is @p{_IONBF}, @p{__libc_stream_end()} shall call
 *   @p{__libc_stream_flush()} once with @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_02}: @p{__libc_stream_end()}
 *   shall call @p msection_leave() once with the lock of @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_END_02}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}: @p{__libc_stream_end()}
 *   shall return the result of @p{__libc_stream_flush()} if it called it, and
 *   @p true if not.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_END_01,
 *     HLRQ_LIBC_STREAM___LIBC_STREAM_END_02}
 *
 * @design
 * 1. Set @p ok to @p true. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}
 * 2. If @p{stream->mode} is equal to @p{_IONBF}:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_01}
 *    1. Call @p{__libc_stream_flush()} with the argument @p stream, and store
 *       the result in @p ok.
 * 3. Call @p msection_leave() with the argument @p{&stream->lock}.
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_02}
 * 4. Return @p ok. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_END_03}
 *
 * @calls
 * - `__libc_stream_flush()`
 * - msection_leave()
 */
bool __libc_stream_end(FILE *stream)
{
    bool ok = true;

    if (stream->mode == _IONBF) {
        ok = __libc_stream_flush(stream);
    }
    msection_leave(&stream->lock);
    return ok;
}

/**
 * @funcname __libc_stream_emit
 *
 * @description
 * Writes a byte of formatted output to a stream: the output function of
 * vfprintf() for the conversion engine; after a refused byte, the others of the
 * call are dropped.
 *
 * @params
 * @table
 * @row{c, char, [in] The byte.}
 * @row{data, void *, [in,out] The output, a @p{stream_out_t}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, stream_out_t *, The output}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_01}: If no byte of the output
 *   was refused, @p{__libc_stream_emit()} shall write @p c to the stream of the
 *   output as @p{__libc_stream_put()} does, and record whether it was refused.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_002}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_01}
 * - @hlrid{HLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_02}: If a byte of the output was
 *   refused, @p{__libc_stream_emit()} shall write nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_002}
 *   @traces_to{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_01}: If @p{out->failed} is
 *   @p false, @p{__libc_stream_emit()} shall call @p{__libc_stream_put()} once
 *   with @p{out->stream} and @p c, and set @p{out->failed} to @p true if it
 *   returns @p false and to @p false if not.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_01}
 * - @llrid{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_02}: If @p{out->failed} is
 *   @p true, @p{__libc_stream_emit()} shall leave the output as it is.
 *   @traced_from{HLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_02}
 *
 * @design
 * 1. Set @p out to @p data. @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_01}
 * 2. If @p{out->failed} is @p false:
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_01},
 *    @llrref{LLRQ_LIBC_STREAM___LIBC_STREAM_EMIT_02}
 *    1. Call @p{__libc_stream_put()} with the arguments @p{out->stream} and
 *       @p c, and set @p{out->failed} to the negation of the result.
 *
 * @calls
 * - `__libc_stream_put()`
 */
void __libc_stream_emit(char c, void *data)
{
    stream_out_t *out = data;

    if (!out->failed) {
        out->failed = !__libc_stream_put(out->stream, c);
    }
}
