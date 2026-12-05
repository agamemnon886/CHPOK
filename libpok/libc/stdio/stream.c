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
 */

/**
 * @file
 * The output streams of libpok (stdout and stderr: the console) and the
 * output operations into them: an operation collects its characters on
 * the caller's stack and writes them under the stream's lock, so outputs
 * of concurrent processes don't mix.
 */

#include "stream.h"
#include <core/syscall.h>
#include <assert.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the callback gets its
 * private data as a pointer to void, which points to the object named by the
 * type it is converted to.
 */

/**
 * @funcname stream_flush
 *
 * @description
 * Writes out a stream's buffer, which isn't empty.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Check that @p{stream->buffer_pos > 0U} holds (assert: stop otherwise).
 * 2. Call the function @p{stream->s_ops->write_bytes} with the arguments
 *    @p stream, @p{stream->buffer} and @p{stream->buffer_pos}.
 * 3. Set @p{stream->buffer_pos} to @p 0.
 *
 * @calls
 * - printf()
 * - abort()
 * - @p{stream->s_ops->write_bytes()} (indirect)
 */
static void stream_flush(FILE* stream)
{
    /* MISRA C:2025 Rule 21.8: see the deviation for assert() in <assert.h>. */
    assert(stream->buffer_pos > 0U);

    stream->s_ops->write_bytes(stream, stream->buffer,
        stream->buffer_pos);
    // TODO: check errors
    stream->buffer_pos = 0;
}

/**
 * @funcname stdio_stream_emit_character
 *
 * @description
 * Writes a character into a stream: into its buffer (flushed when full, or at a
 * newline in line mode), or directly if it has no buffer.
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @row{_stream, void *, [in,out] The stream.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c_real, char, The character}
 * @row{stream, FILE *, The stream}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p stream to @p{_stream}.
 * 2. Set @p c_real to @p c.
 * 3. If @p{stream->buffer_pos} is equal to @p{stream->buffer_size}:
 *    1. If @p{stream->buffer_pos} is not equal to @p{0U}:
 *       1. Call @p stream_flush() with the argument @p stream.
 *    2. Otherwise:
 *       1. Call the function @p{stream->s_ops->write_bytes} with the arguments
 *          @p stream, the address of @p c_real and @p 1.
 *       2. Increment @p{stream->bytes_written}.
 *       3. Return.
 * 4. Set @p{stream->buffer[stream->buffer_pos]} to @p c_real.
 * 5. Increment @p{stream->buffer_pos}.
 * 6. Increment @p{stream->bytes_written}.
 * 7. If @p c_real is equal to @p{'\n'} and @p{stream->buffer_mode} is equal to
 *    @p{_IOLBF}:
 *    1. Call @p stream_flush() with the argument @p stream.
 *
 * @calls
 * - stream_flush()
 * - @p{stream->s_ops->write_bytes()} (indirect)
 */
void stdio_stream_emit_character(char c, void* _stream)
{
    FILE* stream = _stream;
    char c_real = c;

    if(stream->buffer_pos == stream->buffer_size) {
        // Buffer is full or doesn't exist.
        if(stream->buffer_pos != 0U) {
            // Buffer is full. Need to flush it before continue.
            stream_flush(stream);
        }
        else {
            // Buffer doesn't exist. Unconditionally use non-buffered mode.
            stream->s_ops->write_bytes(stream, &c_real, 1);
            stream->bytes_written++;
            // TODO: check errors
            return;
        }
    }

    // Buffer is available. Use it.
    stream->buffer[stream->buffer_pos] = c_real;
    stream->buffer_pos++;
    stream->bytes_written++;
    if((c_real == '\n') && (stream->buffer_mode == _IOLBF)) {
        // In case of newline and per-line mode, flush buffer immediately.
        stream_flush(stream);
    }
}

/**
 * @funcname stdio_stream_complete_operation
 *
 * @description
 * Completes an operation on a stream: the buffer may be used even in _IONBF
 * mode, and is flushed then.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{stream->buffer_pos} is greater than @p{0U} and
 *    @p{stream->buffer_mode} is equal to @p{_IONBF}:
 *    1. Call @p stream_flush() with the argument @p stream.
 *
 * @calls
 * - stream_flush()
 */
void stdio_stream_complete_operation(FILE* stream)
{
    if((stream->buffer_pos > 0U) && (stream->buffer_mode == _IONBF)) {
        // Flush buffer in non-buffered mode.
        stream_flush(stream);
    }
}

/**
 * @funcname stdio_operation_begin
 *
 * @description
 * Starts an output operation into a stream.
 *
 * @params
 * @table
 * @row{op, stdio_operation_t *, [out] The operation.}
 * @row{stream, FILE *, [in] The stream.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{op->stream} to @p stream.
 * 2. Set @p{op->pos} to @p 0.
 * 3. Set @p{op->bytes_written} to @p 0.
 *
 * @calls
 * None.
 */
void stdio_operation_begin(stdio_operation_t* op, FILE* stream)
{
    op->stream = stream;
    op->pos = 0;
    op->bytes_written = 0;
}

/**
 * @funcname stdio_operation_write
 *
 * @description
 * Writes the characters collected by an operation into its stream. The stream's
 * buffer is flushed (in non-buffered mode) before the lock is released, so
 * other processes never see these characters in it.
 *
 * @params
 * @table
 * @row{op, stdio_operation_t *, [in,out] The operation.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @row{stream, FILE *, The stream}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p stream to @p{op->stream}.
 * 2. Call @p msection_enter() with the address of @p{stream->lock}.
 * 3. Set @p i to @p 0; then while @p i is less than @p{op->pos}, repeat (after
 *    each pass: increment @p i):
 *    1. Call @p stdio_stream_emit_character() with the arguments
 *       @p{op->buffer[i]} and @p stream.
 * 4. Call @p stdio_stream_complete_operation() with the argument @p stream.
 * 5. Call @p msection_leave() with the address of @p{stream->lock}.
 * 6. Set @p{op->pos} to @p 0.
 *
 * @calls
 * - msection_enter()
 * - stdio_stream_emit_character()
 * - stdio_stream_complete_operation()
 * - msection_leave()
 */
static void stdio_operation_write(stdio_operation_t* op)
{
    FILE* stream = op->stream;

    msection_enter(&stream->lock);

    for(size_t i = 0; i < op->pos; i++) {
        stdio_stream_emit_character(op->buffer[i], stream);
    }
    stdio_stream_complete_operation(stream);

    msection_leave(&stream->lock);

    op->pos = 0;
}

/**
 * @funcname stdio_operation_emit_character
 *
 * @description
 * The output function of an operation: collects a character (a long output is
 * written by chunks).
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @row{_op, void *, [in,out] The operation.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{op, stdio_operation_t *, The operation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p op to @p{_op}.
 * 2. If @p{op->pos} is equal to @p{sizeof(op->buffer)}:
 *    1. Call @p stdio_operation_write() with the argument @p op.
 * 3. Set @p{op->buffer[op->pos]} to @p c.
 * 4. Increment @p{op->pos}.
 * 5. Increment @p{op->bytes_written}.
 *
 * @calls
 * - stdio_operation_write()
 */
void stdio_operation_emit_character(char c, void* _op)
{
    stdio_operation_t* op = _op;

    if(op->pos == sizeof(op->buffer)) {
        // Long output: write it by chunks.
        stdio_operation_write(op);
    }

    op->buffer[op->pos] = c;
    op->pos++;
    op->bytes_written++;
}

/**
 * @funcname stdio_operation_end
 *
 * @description
 * Completes an operation: writes the remaining characters into the stream.
 *
 * @params
 * @table
 * @row{op, stdio_operation_t *, [in,out] The operation.}
 * @endtable
 *
 * @return The number of characters emitted by the operation.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{op->pos} is greater than @p{0U}:
 *    1. Call @p stdio_operation_write() with the argument @p op.
 * 2. Return @p{op->bytes_written}.
 *
 * @calls
 * - stdio_operation_write()
 */
size_t stdio_operation_end(stdio_operation_t* op)
{
    if(op->pos > 0U) {
        stdio_operation_write(op);
    }

    return op->bytes_written;
}

/**
 * @funcname console_write_bytes
 *
 * @description
 * Writes bytes to the console (the write_bytes callback of the console stream).
 *
 * @params
 * @table
 * @row{stream, FILE *, [in] The stream (not used).}
 * @row{bytes, const char *, [in] The bytes.}
 * @row{size, size_t, [in] Their number.}
 * @endtable
 *
 * @return size.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Mark @p stream as not used.
 * 2. Mark @p{pok_syscall2 (POK_SYSCALL_CONSWRITE, (uintptr_t)bytes,
 *    (uintptr_t)size)} as not used.
 * 3. Return @p size.
 *
 * @calls
 * - lja_do_syscall()
 */
static size_t console_write_bytes(FILE* stream,
    const char* bytes, size_t size)
{
    (void)stream;

    /*
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    (void) pok_syscall2 (POK_SYSCALL_CONSWRITE, (uintptr_t)bytes,
                         (uintptr_t)size);
    // TODO: Check errors.
    return size;
}

static const stdio_stream_ops_t console_stream_ops = {
    .write_bytes = &console_write_bytes
};

static char console_buffer[BUFSIZ];
/* Stream, which is connected to (output) console. */
static FILE console_stream = {
    .buffer = console_buffer,
    .buffer_size = BUFSIZ,
    .buffer_mode = _IONBF,
    .s_ops = &console_stream_ops,
    .buffer_pos = 0,
    .bytes_written = 0,
    .lock = STDIO_STREAM_LOCK_INIT,
};

FILE* stderr = &console_stream;
FILE* stdout = &console_stream;
