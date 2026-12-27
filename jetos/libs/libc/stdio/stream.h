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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants;
 * characters are emitted as char; deviations are documented where a
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; msection_t is used by its typedef name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the comments of the output
 * callbacks name format_emit_fn_t, the type of the new conversion engine.
 * The streams are rewritten: a stream has a buffering mode, its own buffer
 * of BUFSIZ bytes and an error indicator, and each call of an output function
 * holds the lock of the stream for the whole call; the operations of a stream
 * and the output operations of the callers are replaced by the functions
 * __libc_stream_*().
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the tag of FILE is
 * __libc_stream, a name reserved for the implementation, which <stdio.h>
 * makes visible.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The streams of libc: the type FILE and the functions with
 * which the output functions write to a stream.
 */

#ifndef LIBJET_STDIO_STREAM_H
#define LIBJET_STDIO_STREAM_H

/*
 * MISRA C:2025 Rule 21.6 and Rule 5.10 deviation: this header is internal
 * to the <stdio.h> implementation of libc; its functions are
 * called from several files of it, so they have names reserved for the
 * implementation (__libc_), as has the tag of FILE, which <stdio.h> makes
 * visible to the application.
 */
#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <msection.h>

/**
 * @typename FILE
 *
 * @description
 * A stream of the C library (FILE): stdin, stdout or stderr. An output
 * stream (stdout, stderr) writes to the console of the partition: its bytes
 * are kept in its buffer until it is flushed, at once for an unbuffered
 * stream, at a newline for a line buffered one and when the buffer is full.
 * Each call of an output function holds the lock of the stream for the
 * whole call.
 */
struct __libc_stream
{
    char *buffer;          /**< The buffer in use: own, or the application's */
    size_t size;           /**< The size of the buffer in bytes */
    size_t pos;            /**< The bytes in the buffer not yet written */
    int32_t mode;          /**< @p{_IONBF}, @p{_IOLBF} or @p{_IOFBF} */
    bool writable;         /**< Whether it is an output stream */
    bool error;            /**< Its error indicator */
    msection_t lock;       /**< The lock of the stream */
    char own[BUFSIZ];      /**< The buffer of the library */
};

/**
 * @typename stream_out_t
 *
 * @description
 * The output of vfprintf() and the like, the data of __libc_stream_emit(): the
 * stream and whether a write to it failed.
 */
typedef struct {
    FILE *stream;          /**< The stream */
    bool failed;           /**< Whether a write to it failed */
} stream_out_t;

/**
 * @macroname STDIO_STREAM_LOCK_INIT
 *
 * @description
 * The initializer of the lock of a stream: a free critical section (see
 * msection_init()).
 */
#define STDIO_STREAM_LOCK_INIT \
    { .owner = JET_THREAD_ID_NONE, .msection_kernel_flags = 0U }

/** @prototypes */
bool __libc_stream_flush(FILE *stream);
bool __libc_stream_put(FILE *stream, char c);
bool __libc_stream_text(FILE *stream, const char *s);
bool __libc_stream_end(FILE *stream);
void __libc_stream_emit(char c, void *data);
/** @endprototypes */

#endif /* LIBJET_STDIO_STREAM_H */
