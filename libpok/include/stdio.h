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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants;
 * no restrict qualifiers; deviations are documented where a guideline
 * can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: sprintf() and vsprintf() are
 * declared. BUFSIZ is 256; stdin, stdout and stderr are macros that give the
 * addresses of the three streams; fprintf(), vfprintf(), fputc(), putc(),
 * fputs(), fwrite(), fflush(), perror(), setvbuf(), setbuf(), ferror(),
 * feof() and clearerr() are declared. sscanf() and vsscanf() are declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_STDIO_H, so that an application may
 * use every other name. The header makes visible only the names that the
 * standard allows it to: it defines va_list from the type that GCC's
 * <stdarg.h> gives, without the macros of <stdarg.h>, and the tag of FILE is
 * __libc_stream.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
 * the <stdio.h> header of libpok's own C library (partitions are built
 * freestanding, without the system one), so it declares the standard
 * names and defines BUFSIZ, EOF, the _IO*BF buffering modes, va_list and
 * stdin, stdout and stderr, whose streams and the tag of FILE have names
 * reserved for the implementation (__libc_). Its include guard is a name
 * reserved for the implementation, so that an application may use every
 * other name. __need___va_list is the name that GCC's <stdarg.h> takes to
 * define only __gnuc_va_list, the type of va_list, and _VA_LIST_DEFINED
 * the name with which its <stdarg.h> leaves out its own definition of
 * va_list, so that this header doesn't define the macros of <stdarg.h>,
 * which the standard doesn't allow it to.
 *
 * MISRA C:2025 Rule 17.1 deviation (this header): vprintf(), vfprintf(),
 * vsnprintf(), vsprintf() and vsscanf() take a va_list, as in the C
 * standard.
 */
#ifndef _LIBJET_STDIO_H
#define _LIBJET_STDIO_H

#include <stddef.h>
#define __need___va_list
#include <stdarg.h>

#ifndef _VA_LIST_DEFINED
/**
 * @typename va_list
 *
 * @description
 * The arguments of a function with a variable number of arguments, as
 * vprintf() and the like take them (the type of GCC's <stdarg.h>).
 */
typedef __gnuc_va_list va_list;
#define _VA_LIST_DEFINED
#endif

/**
 * @macroname BUFSIZ
 *
 * @description
 * The size of the buffer that setbuf() gives a stream, and of the buffer
 * that each stream of the library has: 256 bytes.
 */
#define BUFSIZ 256U

/**
 * @macroname _IOFBF
 *
 * @description
 * Input/output is fully buffered.
 */
#define _IOFBF 1

/**
 * @macroname _IOLBF
 *
 * @description
 * Input/output is line-buffered.
 */
#define _IOLBF 2

/**
 * @macroname _IONBF
 *
 * @description
 * Input/output is not buffered at all.
 */
#define _IONBF 3

/**
 * @macroname EOF
 *
 * @description
 * The end of a file, or an error (a negative int).
 */
#define EOF ((int)(-1))

typedef struct __libc_stream FILE;

extern FILE __libc_stdin;
extern FILE __libc_stdout;
extern FILE __libc_stderr;

/**
 * @macroname stdin
 *
 * @description
 * The standard input stream, a pointer to FILE: open for reading only, as a
 * partition has no input device.
 */
#define stdin (&__libc_stdin)

/**
 * @macroname stdout
 *
 * @description
 * The standard output stream, a pointer to FILE: it writes to the console of
 * the partition, unbuffered when the partition starts.
 */
#define stdout (&__libc_stdout)

/**
 * @macroname stderr
 *
 * @description
 * The standard error stream, a pointer to FILE: it writes to the console of
 * the partition, unbuffered when the partition starts.
 */
#define stderr (&__libc_stderr)

/**
 * @typename fpos_t
 *
 * @description
 * A position in a file.
 */
typedef size_t fpos_t;

/** @prototypes */
int printf(const char * format, ...)
    __attribute__ ((format(printf, 1, 2)));
int vprintf(const char * format, va_list arg)
    __attribute__ ((format(printf, 1, 0)));

int fprintf(FILE * stream, const char * format, ...)
    __attribute__ ((format(printf, 2, 3)));
int vfprintf(FILE * stream, const char * format, va_list ap)
    __attribute__ ((format(printf, 2, 0)));

int snprintf(char * s, size_t n, const char * format, ...)
    __attribute__ ((format(printf, 3, 4)));
int vsnprintf(char * s, size_t n, const char * format, va_list arg)
    __attribute__ ((format(printf, 3, 0)));

int sprintf(char * s, const char * format, ...)
    __attribute__ ((format(printf, 2, 3)));
int vsprintf(char * s, const char * format, va_list arg)
    __attribute__ ((format(printf, 2, 0)));

int sscanf(const char *s, const char *format, ...)
    __attribute__ ((format(scanf, 2, 3)));
int vsscanf(const char *s, const char *format, va_list arg)
    __attribute__ ((format(scanf, 2, 0)));

int fputc(int c, FILE *stream);
int putc(int c, FILE *stream);
int putchar(int c);
int fputs(const char *s, FILE *stream);
int puts(const char *s);
size_t fwrite(const void *ptr, size_t size, size_t nitems, FILE *stream);
int fflush(FILE *stream);
void perror(const char *s);
int setvbuf(FILE *stream, char *buf, int type, size_t size);
void setbuf(FILE *stream, char *buf);
int ferror(FILE *stream);
int feof(FILE *stream);
void clearerr(FILE *stream);
/** @endprototypes */

#endif /* _LIBJET_STDIO_H */
