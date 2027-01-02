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

// Test of the streams, partition P1: fclose(), freopen() and fileno().

#include "../../checks.h"
#include "tests.h"

static void test_fclose(void)
{
    const char *const path = "/work/close";
    const int lowest = open("/work", O_RDONLY);
    FILE *stream;

    (void) close(lowest);
    stream = fopen(path, "w");
    check("SRQ_LIBC_STDIO_035: the lowest descriptor is taken", fileno(stream),
          lowest);
    check("SRQ_LIBC_STDIO_042: the stream uses it", write(lowest, "1", 1U), 1);
    (void) fputs("2", stream);
    (void) fflush(stream);
    check("  in turn", write(lowest, "3", 1U), 1);
    check("SRQ_LIBC_STDIO_034: fclose()", fclose(stream), 0);
    errno = 0;
    check("  the descriptor is closed, too", write(lowest, "4", 1U), -1);
    check_error("  EBADF", EBADF);
    check_file("  the file", path, "123");

    stream = fopen(path, "r");
    check("  a stream that has read ahead", fgetc(stream), (int) '1');
    check("  closed", fclose(stream), 0);

    stream = fopen(path, "r");
    (void) close(lowest);
    errno = 0;
    check("SRQ_LIBC_STDIO_035: no descriptor", fileno(stream), -1);
    check_error("  EBADF", EBADF);
    (void) fclose(stream);
    (void) unlink(path);
}

static void test_freopen(void)
{
    FILE *const first = fopen("/work/one", "w");
    FILE *stream;

    (void) fputs("one", first);
    create("/work/two", "two");
    stream = freopen("/work/two", "r", first);
    check_true("SRQ_LIBC_STDIO_033: freopen() gives the same stream",
               stream == first);
    check_file("  the first file has its bytes", "/work/one", "one");
    check("  the stream has the second one", fgetc(stream), (int) 't');
    (void) fseek(stream, 0, SEEK_END);
    check("  its end", fgetc(stream), EOF);
    (void) close(fileno(stream));
    (void) fflush(stream);

    stream = freopen("/work/two", "a+", stream);
    check_true("  the same file, without the descriptor", stream == first);
    check("  the indicators are cleared", feof(stream) + ferror(stream), 0);
    check("  its mode is another one", fputc('!', stream), (int) '!');
    check("  closed", fclose(stream), 0);
    check_file("  the file", "/work/two", "two!");
}

// Without a path, only the mode could change, and it can't.
static void test_mode_only(void)
{
    FILE *const stream = fopen("/work/one", "r+");
    FILE *other;

    (void) fseek(stream, 0, SEEK_END);
    (void) fgetc(stream);
    (void) fputs("+", stream);
    // So many bytes can't be: this sets the error indicator.
    (void) fwrite("", SIZE_MAX, 2U, stream);
    check("  both indicators are set", feof(stream) + ferror(stream), 2);
    errno = 0;
    check_true("SRQ_LIBC_STDIO_033: no path",
               freopen(NULL, "w", stream) == NULL);
    check_error("  EBADF", EBADF);
    check_file("  the bytes are written", "/work/one", "one+");
    check("  the indicators are cleared", feof(stream) + ferror(stream), 0);
    other = fopen("/work/two", "r");
    check_true("  no other file gets the stream", other != stream);
    check("  closed", fclose(other), 0);
    check("  the stream is still open", fputc('!', stream), (int) '!');
    check("  closed", fclose(stream), 0);
    check_file("  the file", "/work/one", "one+!");
}

// A stream that freopen() can't open is closed, and can be used again.
static void test_failures(void)
{
    static FILE *streams[STREAMS];
    int64_t count = 0;

    for (int i = 0; i < STREAMS; i++) {
        FILE *const stream = fopen("/work/one", "a");

        (void) fputs(".", stream);
        errno = 0;
        if (freopen("/work/none/file", "w", stream) == NULL) {
            count++;
        }
        check_error("SRQ_LIBC_STDIO_033: no directory", ENOENT);
    }
    check("  freopen() gives no stream", count, STREAMS);
    check("  but all bytes are written", size_of("/work/one"), 5 + STREAMS);
    errno = 0;
    streams[0] = fopen("/work/one", "r");
    check_true("  a wrong mode", freopen("/work/two", "t", streams[0]) == NULL);
    check_error("  EINVAL", EINVAL);
    count = 0;
    for (int i = 0; i < STREAMS; i++) {
        streams[i] = fopen("/work/one", "r");
        if (streams[i] != NULL) {
            count++;
        }
    }
    check("SRQ_LIBC_STDIO_043: none is lost", count, STREAMS);
    for (int i = 0; i < STREAMS; i++) {
        (void) fclose(streams[i]);
    }
}

// fflush() without a stream.
static void test_all(void)
{
    FILE *const one = fopen("/work/one", "w");
    FILE *const two = fopen("/work/two", "r");
    FILE *const gone = fopen("/work/gone", "w");

    (void) fputs("first", one);
    (void) fgetc(two);
    check("SRQ_LIBC_STDIO_016: all streams", fflush(NULL), 0);
    check_file("  this one is written", "/work/one", "first");
    check("  this one has gone back", lseek(fileno(two), 0, SEEK_CUR), 1);

    (void) fputs("x", gone);
    (void) close(fileno(gone));
    (void) fputs("second", one);
    errno = 0;
    check("  one without a descriptor", fflush(NULL), EOF);
    check_error("  EBADF", EBADF);
    check_file("  the others are written", "/work/one", "firstsecond");
    (void) fclose(gone);
    check("  closed", fclose(one), 0);
    check("  closed, too", fclose(two), 0);
}

void test_close(void)
{
    test_fclose();
    test_freopen();
    test_mode_only();
    test_failures();
    test_all();
    (void) unlink("/work/one");
    (void) unlink("/work/two");
    (void) unlink("/work/gone");
}
