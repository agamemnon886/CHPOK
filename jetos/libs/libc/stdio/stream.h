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
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: streams for files: a stream has a
 * descriptor, operations that reach its file or the console, and a buffer that
 * it reads with, too.
 */

/*
 * The streams of libc: the type FILE and the functions with which the functions
 * of <stdio.h> read and write a stream.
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
#include <sys/types.h>
#include <msection.h>

/**
 * @typename __libc_stream_read_fn_t
 *
 * @description
 * Reads bytes for a stream. The parameters, the result and the error numbers
 * are those of read().
 */
typedef ssize_t (*__libc_stream_read_fn_t)(int fildes, void *buf,
                                           size_t nbyte);

/**
 * @typename __libc_stream_write_fn_t
 *
 * @description
 * Writes bytes for a stream. The parameters, the result and the error numbers
 * are those of write().
 */
typedef ssize_t (*__libc_stream_write_fn_t)(int fildes, const void *buf,
                                            size_t nbyte);

/**
 * @typename __libc_stream_seek_fn_t
 *
 * @description
 * Sets or tells for a stream where the next read or write begins. The
 * parameters, the result and the error numbers are those of lseek().
 */
typedef off_t (*__libc_stream_seek_fn_t)(int fildes, off_t offset, int whence);

/**
 * @typename __libc_stream_operations_t
 *
 * @description
 * How a stream reaches the console or its file.
 */
typedef struct {
    __libc_stream_read_fn_t read_bytes; /**< Reads bytes. */
    __libc_stream_write_fn_t write_bytes; /**< Writes bytes. */
    __libc_stream_seek_fn_t seek; /**< Moves to another place. */
} __libc_stream_operations_t;

/**
 * @typename FILE
 *
 * @description
 * A stream of the C library.
 */
struct __libc_stream
{
    msection_t lock;       /**< Its critical section: one call at a time */
    /** How it reaches the console or its file */
    const __libc_stream_operations_t *operations;
    int fildes;            /**< Its descriptor, or -1 if it is closed */
    int32_t mode;          /**< @p{_IONBF}, @p{_IOLBF} or @p{_IOFBF} */
    char *buffer;          /**< The buffer in use: own, or the application's */
    size_t size;           /**< The size of the buffer in bytes */
    /** How many bytes at the start of the buffer are not written yet */
    size_t unwritten;
    size_t next;           /**< Where the next byte to read is in the buffer */
    /** How many bytes from there on have been read ahead: if there are some,
     * none is unwritten */
    size_t unread;
    bool is_used;          /**< Whether it is one that fopen() has given */
    bool readable;         /**< Whether it is open for reading */
    bool writable;         /**< Whether it is open for writing */
    bool appends;          /**< Whether it writes only at the end of its file */
    bool error;            /**< Its error indicator */
    bool at_end;           /**< Its end-of-file indicator */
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

/**
 * @macroname STREAMS_STANDARD
 *
 * @description
 * The number of the standard streams: stdin, stdout and stderr.
 */
#define STREAMS_STANDARD 3

/**
 * @macroname STREAMS_OPENED
 *
 * @description
 * How many streams fopen() can open: @p{FOPEN_MAX} without the standard ones.
 */
#define STREAMS_OPENED (FOPEN_MAX - STREAMS_STANDARD)

/**
 * @macroname STREAM_MODIFIERS
 *
 * @description
 * The characters that can follow the first one of a mode of fopen().
 */
#define STREAM_MODIFIERS "+bex"

/**
 * @macroname STREAM_PERMISSIONS
 *
 * @description
 * The permissions of a file that fopen() creates: everybody may read and write
 * it, unless umask() says something else.
 */
#define STREAM_PERMISSIONS \
    (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH)

/*
 * The streams of fopen(), STREAMS_OPENED of them: NULL before its first call,
 * so that a partition that doesn't use it doesn't need their memory. In the
 * critical section __libc_streams_section, as is_used of each of them.
 */
extern FILE *__libc_streams;
extern msection_t __libc_streams_section;

/* How a stream reads and writes through its descriptor. */
extern const __libc_stream_operations_t __libc_file_operations;

/** @prototypes */

/*
 * The functions below are called in the critical section of the stream, unless
 * they say something else.
 */

/*
 * Writes what the stream has in its buffer. Returns how many bytes could not be
 * written: they are lost.
 */
size_t __libc_stream_flush(FILE *stream);

/*
 * Lets the offset of the file be the place of the stream: writes what is
 * unwritten, or goes back behind what has been read ahead.
 */
bool __libc_stream_sync(FILE *stream);

/* Writes a byte, several, or a string, into the buffer or to the file. */
bool __libc_stream_put(FILE *stream, char c);
size_t __libc_stream_write(FILE *stream, const char *bytes, size_t size);
bool __libc_stream_text(FILE *stream, const char *s);

/*
 * Ends a call that writes, and leaves the critical section. Returns how many
 * bytes an unbuffered stream could not write.
 */
size_t __libc_stream_end(FILE *stream);

/* The same as __libc_stream_put(), for __libc_format(). */
void __libc_stream_emit(char c, void *data);

/*
 * Reads bytes from the buffer or from the file. Returns how many: fewer only at
 * the end of the file or after an error.
 */
size_t __libc_stream_read(FILE *stream, char *bytes, size_t size);

/* Makes the flags of open() of the mode of fopen(), or -1 for a wrong one. */
int __libc_stream_flags(const char *mode);

/* Opens a file for a closed stream. */
bool __libc_stream_open(FILE *stream, const char *pathname, int flags);

/*
 * Writes what the stream has in its buffer, and closes it. Returns whether both
 * succeeded: it is closed in any case.
 */
bool __libc_stream_close(FILE *stream);

/*
 * Takes a closed stream for fopen(), or NULL if all are used, and gives one
 * back. In no critical section.
 */
FILE *__libc_stream_take(void);
void __libc_stream_give_back(FILE *stream);

/*
 * Lets the standard stream with a descriptor write and read through it: close()
 * is going to close it. In no critical section.
 */
void __libc_stream_leave_console(int fildes);

/** @endprototypes */

#endif /* LIBJET_STDIO_STREAM_H */
