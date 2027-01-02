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

// Test of the streams, partition P1: the functions that read.

#include "../../checks.h"
#include "tests.h"

// The size of the file that is larger than the buffer.
#define SIZE 1000U
// The size of the pieces in which it is read.
#define PIECE 37U

static char pattern[SIZE];

static void test_fgetc(void)
{
    const char *const path = "/work/bytes";
    FILE *stream;

    create(path, "a\xff");
    stream = fopen(path, "r");
    check("SRQ_LIBC_STDIO_036: fgetc()", fgetc(stream), (int) 'a');
    check("  not EOF, but 255", fgetc(stream), 255);
    check("SRQ_LIBC_STDIO_021: the last byte isn't the end", feof(stream), 0);
    check("SRQ_LIBC_STDIO_036: the end of the file", fgetc(stream), EOF);
    check("SRQ_LIBC_STDIO_021: feof()", feof(stream), 1);
    check("  that is no error", ferror(stream), 0);

    create(path, "a\xff" "b");
    check("SRQ_LIBC_STDIO_036: the indicator stays", fgetc(stream), EOF);
    clearerr(stream);
    check("SRQ_LIBC_STDIO_022: clearerr()", feof(stream), 0);
    check("SRQ_LIBC_STDIO_036: what has come meanwhile", fgetc(stream),
          (int) 'b');
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

static void test_fgets(void)
{
    const char *const path = "/work/lines";
    char line[8] = "";
    FILE *stream;

    create(path, "first\n\n12345678\nlast");
    stream = fopen(path, "r");
    check_true("SRQ_LIBC_STDIO_037: fgets()",
               fgets(line, (int) sizeof(line), stream) == line);
    check_text("  a line with its newline", line, "first\n");
    (void) fgets(line, (int) sizeof(line), stream);
    check_text("  an empty line", line, "\n");
    (void) fgets(line, (int) sizeof(line), stream);
    check_text("  as much as the array has room for", line, "1234567");
    check_true("  no byte of the file", fgets(line, 1, stream) == line);
    check_text("  an empty string", line, "");
    errno = 0;
    check_true("  no array", fgets(line, 0, stream) == NULL);
    check_error("  EINVAL", EINVAL);
    (void) fgets(line, (int) sizeof(line), stream);
    check_text("  the rest of the line", line, "8\n");
    check_true("  the last line has no newline",
               fgets(line, (int) sizeof(line), stream) == line);
    check_text("  its text", line, "last");
    check("SRQ_LIBC_STDIO_021: feof()", feof(stream), 1);
    check_true("SRQ_LIBC_STDIO_037: there are no more",
               fgets(line, (int) sizeof(line), stream) == NULL);
    check_text("  the array stays", line, "last");
    check("  that is no error", ferror(stream), 0);
    check("  closed", fclose(stream), 0);

    // The line is exactly as long as the array allows.
    create(path, "123456\n7");
    stream = fopen(path, "r");
    (void) fgets(line, (int) sizeof(line), stream);
    check_text("SRQ_LIBC_STDIO_037: the newline is the last one", line,
               "123456\n");
    check("  the next byte", fgetc(stream), (int) '7');
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

static void test_fread(void)
{
    const char *const path = "/work/objects";
    char objects[9] = "........";
    FILE *stream;

    create(path, "aabbc");
    stream = fopen(path, "r");
    check("SRQ_LIBC_STDIO_038: no object",
          (int64_t) fread(objects, 0U, 1U, stream), 0);
    check("  nor here", (int64_t) fread(objects, 1U, 0U, stream), 0);
    check_true("  the array stays", has_bytes(objects, "........", 8U));
    errno = 0;
    check("  too large for the memory",
          (int64_t) fread(objects, (SIZE_MAX / 2U) + 1U, 2U, stream), 0);
    check_error("  EINVAL", EINVAL);
    check("  that is an error", ferror(stream), 1);
    clearerr(stream);
    check("SRQ_LIBC_STDIO_038: one object",
          (int64_t) fread(objects, 2U, 1U, stream), 1);
    check_true("  its bytes", has_bytes(objects, "aa......", 8U));
    check("SRQ_LIBC_STDIO_021: not the end yet", feof(stream), 0);
    check("SRQ_LIBC_STDIO_038: only one is whole",
          (int64_t) fread(objects, 2U, 4U, stream), 1);
    check_true("  its bytes", has_bytes(objects, "bb", 2U));
    check("SRQ_LIBC_STDIO_021: the end", feof(stream), 1);
    check("SRQ_LIBC_STDIO_038: nothing more",
          (int64_t) fread(objects, 1U, 1U, stream), 0);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// A file that is larger than the buffer, in pieces that don't fit into it.
static void test_large(void)
{
    static char copy[SIZE + PIECE];
    const char *const path = "/work/large";
    FILE *stream = fopen(path, "w");
    size_t size = 0U;
    size_t count = PIECE;

    fill(pattern, sizeof(pattern));
    (void) fwrite(pattern, 1U, sizeof(pattern), stream);
    check("  a large file", fclose(stream), 0);
    stream = fopen(path, "r");
    while (count == PIECE) {
        count = fread(&copy[size], 1U, PIECE, stream);
        size += count;
    }
    check("SRQ_LIBC_STDIO_038: its size", (int64_t) size, (int64_t) SIZE);
    check_true("  its bytes", is_filled(copy, size, 0U));
    check("SRQ_LIBC_STDIO_039: back", fseek(stream, 1, SEEK_SET), 0);
    (void) memset(copy, 0, sizeof(copy));
    check("SRQ_LIBC_STDIO_038: all in one call",
          (int64_t) fread(copy, 1U, sizeof(copy), stream), (int64_t) SIZE - 1);
    check_true("  its bytes", is_filled(copy, SIZE - 1U, 1U));
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// Where the offset of the descriptor is.
static int64_t offset_of(FILE *stream)
{
    return lseek(fileno(stream), 0, SEEK_CUR);
}

// What a stream reads ahead.
static void test_ahead(void)
{
    const char *const path = "/work/ahead";
    char three[3];
    FILE *stream;

    create(path, "0123456789");
    stream = fopen(path, "r");
    (void) fgetc(stream);
    check("SRQ_LIBC_STDIO_041: it has read ahead", offset_of(stream), 10);
    check("SRQ_LIBC_STDIO_016: fflush()", fflush(stream), 0);
    check("  the descriptor is where the stream is", offset_of(stream), 1);
    check("  the next byte", fgetc(stream), (int) '1');
    check("SRQ_LIBC_STDIO_018: unbuffered",
          setvbuf(stream, NULL, _IONBF, 0U), 0);
    check("  nothing is ahead", offset_of(stream), 2);
    (void) fgetc(stream);
    check("  nor after fgetc()", offset_of(stream), 3);
    check("  nor after fread()", (int64_t) fread(three, 1U, 3U, stream), 3);
    check_true("  these three", has_bytes(three, "345", 3U));
    check("  the descriptor", offset_of(stream), 6);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// An unbuffered stream reads more than its buffer has room for.
static void test_unbuffered(void)
{
    static char copy[SIZE];
    const char *const path = "/work/large";
    FILE *stream = fopen(path, "w");

    (void) fwrite(pattern, 1U, sizeof(pattern), stream);
    check("  a large file", fclose(stream), 0);
    stream = fopen(path, "r");
    (void) setvbuf(stream, NULL, _IONBF, 0U);
    check("SRQ_LIBC_STDIO_038: all but the last byte",
          (int64_t) fread(copy, SIZE - 1U, 1U, stream), 1);
    check_true("  the bytes", is_filled(copy, SIZE - 1U, 0U));
    check("  nothing is read ahead", offset_of(stream), (int64_t) SIZE - 1);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// The application closes the descriptor of a stream itself.
static void test_input_gone(void)
{
    const char *const path = "/work/gone";
    char line[16] = "";
    FILE *stream;

    create(path, "one\ntwo");
    stream = fopen(path, "r");
    (void) fgets(line, (int) sizeof(line), stream);
    check("  the descriptor is closed", close(fileno(stream)), 0);
    errno = 0;
    check("SRQ_LIBC_STDIO_016: fflush() can't go back", fflush(stream), EOF);
    check_error("  EBADF", EBADF);
    check("  the error indicator", ferror(stream), 1);
    clearerr(stream);
    check("SRQ_LIBC_STDIO_036: what it has read ahead", fgetc(stream),
          (int) 't');
    errno = 0;
    check_true("SRQ_LIBC_STDIO_037: an error in a line",
               fgets(line, (int) sizeof(line), stream) == NULL);
    check_error("  EBADF", EBADF);
    check("  the error indicator", ferror(stream), 1);
    check("  not the end", feof(stream), 0);
    check("SRQ_LIBC_STDIO_038: fread()",
          (int64_t) fread(line, 1U, 1U, stream), 0);
    check_error("  EBADF", EBADF);
    check("SRQ_LIBC_STDIO_034: fclose()", fclose(stream), EOF);
    check_error("  EBADF", EBADF);
    (void) unlink(path);
}

void test_input(void)
{
    test_fgetc();
    test_fgets();
    test_fread();
    test_large();
    test_ahead();
    test_unbuffered();
    test_input_gone();
}
