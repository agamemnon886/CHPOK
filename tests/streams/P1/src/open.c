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

// Test of the streams, partition P1: fopen(), and how many can be open.

#include <limits.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

// A mode of fopen(), and what it means.
typedef struct {
    const char *mode; // The mode.
    bool reads; // Whether the stream can read.
    bool writes; // Whether it can write.
    bool creates; // Whether a file is created that isn't there.
    bool empties; // Whether it loses what the file had.
    bool appends; // Whether it writes only at the end.
} mode_case_t;

// Tells what is wrong with a path and a mode: 0 or the error number.
static int32_t try_open(const char *path, const char *mode)
{
    FILE *stream;
    int32_t error = 0;

    errno = 0;
    stream = fopen(path, mode);
    if (stream == NULL) {
        error = errno;
        errno = 0;
    } else {
        check("  it is closed", fclose(stream), 0);
    }

    return error;
}

// What a stream in a mode does with a file that has the text "old".
static void test_mode(const mode_case_t *wanted)
{
    const char *const path = "/work/mode";
    const char *text = "old";
    FILE *stream;
    int first = EOF;

    create(path, "old");
    stream = fopen(path, wanted->mode);
    check_true("SRQ_LIBC_STDIO_032: the file is open", stream != NULL);
    if (wanted->reads && !wanted->empties) {
        first = (int) 'o';
    }
    check("SRQ_LIBC_STDIO_044: its first byte", fgetc(stream), first);
    if (wanted->reads) {
        check("  no error", ferror(stream), 0);
    } else {
        check_error("SRQ_LIBC_STDIO_036: not open for reading", EBADF);
        check("  an error", ferror(stream), 1);
    }
    if (wanted->writes) {
        check("  back to the start", fseek(stream, 0, SEEK_SET), 0);
        check("SRQ_LIBC_STDIO_010: a byte is written", fputc('N', stream),
              (int) 'N');
        if (wanted->appends) {
            text = "oldN";
        } else if (wanted->empties) {
            text = "N";
        } else {
            text = "Nld";
        }
    }
    check("SRQ_LIBC_STDIO_034: it is closed", fclose(stream), 0);
    check_file("SRQ_LIBC_STDIO_032: the file then", path, text);
    check("  it is removed", unlink(path), 0);
    if (wanted->creates) {
        check("  it is created", try_open(path, wanted->mode), 0);
        check("  empty", size_of(path), 0);
        (void) unlink(path);
    } else {
        check("  none is created", try_open(path, wanted->mode), ENOENT);
        check("  none is there", size_of(path), -1);
    }
}

static void test_modes(void)
{
    // The characters behind the first one can be in any order.
    static const mode_case_t modes[] = {
        { "r", true, false, false, false, false },
        { "rb", true, false, false, false, false },
        { "re", true, false, false, false, false },
        { "rx", true, false, false, false, false },
        { "r+", true, true, false, false, false },
        { "r+b", true, true, false, false, false },
        { "rb+", true, true, false, false, false },
        { "rbxe+", true, true, false, false, false },
        { "w", false, true, true, true, false },
        { "wb", false, true, true, true, false },
        { "we", false, true, true, true, false },
        { "w+", true, true, true, true, false },
        { "w+b", true, true, true, true, false },
        { "web+", true, true, true, true, false },
        { "a", false, true, true, false, true },
        { "ab", false, true, true, false, true },
        { "a+", true, true, true, false, true },
        { "a+b", true, true, true, false, true },
        { "aeb+", true, true, true, false, true }
    };

    for (size_t i = 0U; i < (sizeof(modes) / sizeof(modes[0])); i++) {
        (void) printf("mode \"%s\":\n", modes[i].mode);
        test_mode(&modes[i]);
    }
}

// With x, the file has to be a new one.
static void test_exclusive(void)
{
    static const char *const exclusive[] = { "wx", "ax", "w+x", "wx+", "axbe" };

    for (size_t i = 0U; i < (sizeof(exclusive) / sizeof(exclusive[0])); i++) {
        check("SRQ_LIBC_STDIO_032: a new file, only with x",
              try_open("/work/x", exclusive[i]), 0);
        check("  it exists", try_open("/work/x", exclusive[i]), EEXIST);
        check("  it is removed", unlink("/work/x"), 0);
    }
}

static void test_wrong_modes(void)
{
    static const char *const wrong[] = {
        "", "q", "R", "+r", "b", "rw", "wr", "w ", "a,", "r,ccs=UTF-8", "w+q"
    };

    create("/work/kept", "kept");
    for (size_t i = 0U; i < (sizeof(wrong) / sizeof(wrong[0])); i++) {
        check("SRQ_LIBC_STDIO_032: there is no such mode",
              try_open("/work/kept", wrong[i]), EINVAL);
    }
    check_file("  the file stays", "/work/kept", "kept");
    (void) unlink("/work/kept");
}

static void test_errors(void)
{
    static const char name[] = "/work/0123456789012345678901234567890123456789"
                               "012345678901234567890123";

    create("/work/file", "text");
    check("SRQ_LIBC_STDIO_032: an empty path", try_open("", "w"), ENOENT);
    check("  no such directory", try_open("/work/none/f", "w"), ENOENT);
    check("  a file as a directory", try_open("/work/file/f", "r"), ENOTDIR);
    check("  a directory", try_open("/work", "w"), EISDIR);
    check("  a volume of P2", try_open("/report/new", "a"), EROFS);
    check("  the root directory", try_open("/new", "w"), EROFS);
    check("  a name that is too long", try_open(name, "w"), ENAMETOOLONG);
    (void) unlink("/work/file");
}

// The permissions of a new file, and a directory.
static void test_others(void)
{
    const mode_t before = umask(S_IWGRP | S_IWOTH);
    struct stat status;
    FILE *stream = fopen("/work/new", "w");
    mode_t permissions;

    check("SRQ_LIBC_STDIO_032: fstat()", fstat(fileno(stream), &status), 0);
    permissions = status.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
    check_true("  everybody may read it, and umask() counts",
               permissions == (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH));
    check("  it is closed", fclose(stream), 0);
    (void) umask(before);
    (void) unlink("/work/new");

    stream = fopen("/work", "r");
    check_true("  a directory can be opened", stream != NULL);
    errno = 0;
    check("  but not read", fgetc(stream), EOF);
    check_error("  since it is one", EISDIR);
    check("  it is closed, too", fclose(stream), 0);
}

// Opens streams until no more can be open. Returns how many.
static int64_t open_all(FILE *streams[])
{
    int64_t count = 0;

    for (int i = 0; i < STREAMS; i++) {
        streams[i] = fopen("/work/many", "r");
        if (streams[i] != NULL) {
            count++;
        }
    }

    return count;
}

static void close_all(FILE *const streams[])
{
    int64_t count = 0;

    for (int i = 0; i < STREAMS; i++) {
        if (fclose(streams[i]) == 0) {
            count++;
        }
    }
    check("  all are closed", count, STREAMS);
}

static void test_many(void)
{
    static FILE *streams[STREAMS];
    int descriptors[OPEN_MAX];
    int n = 0;

    create("/work/many", "many");
    check("SRQ_LIBC_STDIO_043: so many streams", open_all(streams), STREAMS);
    check("  no more", try_open("/work/many", "w"), EMFILE);
    check_file("  and nothing has happened to the file", "/work/many", "many");
    check("  one is closed", fclose(streams[0]), 0);
    streams[0] = fopen("/work/many", "r");
    check_true("  then there is one", streams[0] != NULL);
    check("  it reads", fgetc(streams[0]), (int) 'm');
    close_all(streams);

    descriptors[0] = open("/work/many", O_RDONLY);
    while (descriptors[n] >= 0) {
        n++;
        descriptors[n] = open("/work/many", O_RDONLY);
    }
    check("SRQ_LIBC_STDIO_032: no descriptor is free",
          try_open("/work/many", "r"), EMFILE);
    while (n > 0) {
        n--;
        (void) close(descriptors[n]);
    }
    check("  the stream is not lost", open_all(streams), STREAMS);
    close_all(streams);
    (void) unlink("/work/many");
}

void test_open(void)
{
    test_modes();
    test_exclusive();
    test_wrong_modes();
    test_errors();
    test_others();
    test_many();
}
