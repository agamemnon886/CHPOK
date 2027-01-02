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

/*
	Test of the streams, partition P1: fseek(), ftell() and their relatives,
	and streams that read and write.

	MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this file): the result
	of ftell() is checked, which also tells whether it has failed.
*/

#include <limits.h>
#include "../../checks.h"
#include "tests.h"

// fseek() and ftell() while a stream reads.
static void test_reading(void)
{
    const char *const path = "/work/digits";
    FILE *stream;

    create(path, "0123456789");
    stream = fopen(path, "r");
    check("SRQ_LIBC_STDIO_040: ftell() at the start", ftell(stream), 0);
    (void) fgetc(stream);
    check("  behind a byte", ftell(stream), 1);
    check("SRQ_LIBC_STDIO_039: from the start", fseek(stream, 4, SEEK_SET), 0);
    check("  this byte", fgetc(stream), (int) '4');
    check("  from there", fseek(stream, -2, SEEK_CUR), 0);
    check("  this byte", fgetc(stream), (int) '3');
    check("  on", fseeko(stream, 3, SEEK_CUR), 0);
    check("  this byte", fgetc(stream), (int) '7');
    check("  from the end", fseek(stream, -1, SEEK_END), 0);
    check("SRQ_LIBC_STDIO_040: ftello()", ftello(stream), 9);
    check("  this byte", fgetc(stream), (int) '9');
    check("  the end", fgetc(stream), EOF);
    check("SRQ_LIBC_STDIO_040: ftell() at the end", ftell(stream), 10);
    check("SRQ_LIBC_STDIO_039: to the same place", fseek(stream, 0, SEEK_CUR),
          0);
    check("  the indicator is cleared", feof(stream), 0);

    (void) fseek(stream, 2, SEEK_SET);
    (void) fgetc(stream);
    errno = 0;
    check("SRQ_LIBC_STDIO_039: before the start", fseek(stream, -4, SEEK_CUR),
          -1);
    check_error("  EINVAL", EINVAL);
    check("  no such place to count from", fseek(stream, 0, 3), -1);
    check_error("  EINVAL", EINVAL);
    check("  that is no error of the stream", ferror(stream), 0);
    check("  the stream is where it was", ftell(stream), 3);
    check("  the next byte", fgetc(stream), (int) '3');
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// The largest place, and one behind it.
static void test_far(void)
{
    const char *const path = "/work/far";
    FILE *stream = fopen(path, "w");

    check("SRQ_LIBC_STDIO_039: as far as possible",
          fseeko(stream, LLONG_MAX, SEEK_SET), 0);
    check("SRQ_LIBC_STDIO_040: ftello()", ftello(stream), LLONG_MAX);
    errno = 0;
    check("SRQ_LIBC_STDIO_039: farther", fseeko(stream, 1, SEEK_CUR), -1);
    check_error("  EOVERFLOW", EOVERFLOW);
    check("  a byte there", fputc('x', stream), (int) 'x');
    errno = 0;
    check("SRQ_LIBC_STDIO_040: behind it", ftell(stream), -1);
    check_error("  EOVERFLOW", EOVERFLOW);
    check("SRQ_LIBC_STDIO_034: it can't be written", fclose(stream), EOF);
    check_error("  EFBIG", EFBIG);
    (void) unlink(path);
}

// A place behind the end of the file.
static void test_behind(void)
{
    const char *const path = "/work/behind";
    char text[7] = "......";
    FILE *stream = fopen(path, "w+");

    (void) fputs("ab", stream);
    check("SRQ_LIBC_STDIO_039: behind the end", fseek(stream, 5, SEEK_SET), 0);
    check_file("  what was in the buffer is written", path, "ab");
    check("  the file doesn't grow", size_of(path), 2);
    check("  nothing is there", fgetc(stream), EOF);
    (void) fseek(stream, 5, SEEK_SET);
    (void) fputc('f', stream);
    check("SRQ_LIBC_STDIO_040: with a byte in the buffer", ftell(stream), 6);
    (void) fseek(stream, 0, SEEK_SET);
    check("SRQ_LIBC_STDIO_038: fread()", (int64_t) fread(text, 1U, 6U, stream),
          6);
    check_true("  zeros between them", has_bytes(text, "ab\0\0\0" "f", 6U));
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

/*
	Output behind input, and input behind output. The standard wants an
	fseek() or fflush() between them, but here it isn't needed.
*/
static void test_update(void)
{
    const char *const path = "/work/update";
    FILE *stream;

    create(path, "0123456789");
    stream = fopen(path, "r+");
    check("SRQ_LIBC_STDIO_036: a byte", fgetc(stream), (int) '0');
    check("SRQ_LIBC_STDIO_010: the next one is written", fputc('x', stream),
          (int) 'x');
    check("SRQ_LIBC_STDIO_036: the one behind it", fgetc(stream), (int) '2');
    check("SRQ_LIBC_STDIO_040: where it is", ftell(stream), 3);
    check("SRQ_LIBC_STDIO_014: two more", fputs("yz", stream), 0);
    check("SRQ_LIBC_STDIO_040: where it is", ftell(stream), 5);
    check("SRQ_LIBC_STDIO_016: fflush()", fflush(stream), 0);
    check_file("  the file", path, "0x2yz56789");
    check("SRQ_LIBC_STDIO_036: on from there", fgetc(stream), (int) '5');

    (void) fseek(stream, 0, SEEK_END);
    check("  the end", fgetc(stream), EOF);
    check("SRQ_LIBC_STDIO_010: more", fputc('+', stream), (int) '+');
    check("SRQ_LIBC_STDIO_021: the indicator stays", feof(stream), 1);
    check("  closed", fclose(stream), 0);
    check_file("  the file", path, "0x2yz56789+");

    // The descriptor is gone: no byte can be written behind what was read.
    stream = fopen(path, "r+");
    (void) fgetc(stream);
    (void) close(fileno(stream));
    errno = 0;
    check("SRQ_LIBC_STDIO_010: without the descriptor", fputc('x', stream),
          EOF);
    check_error("  EBADF", EBADF);
    check("  the error indicator", ferror(stream), 1);
    check("SRQ_LIBC_STDIO_040: ftell()", ftell(stream), -1);
    check_error("  EBADF", EBADF);
    check("SRQ_LIBC_STDIO_018: setvbuf()", setvbuf(stream, NULL, _IONBF, 0U),
          -1);
    (void) fclose(stream);
    (void) unlink(path);
}

// Modes with a: each byte goes to the end of the file.
static void test_append(void)
{
    const char *const path = "/work/append";
    FILE *stream;

    create(path, "old");
    stream = fopen(path, "a");
    check("SRQ_LIBC_STDIO_044: it begins at the end", ftell(stream), 3);
    (void) fputs("-1", stream);
    check("SRQ_LIBC_STDIO_040: with two bytes", ftell(stream), 5);
    check("SRQ_LIBC_STDIO_039: to the start", fseek(stream, 0, SEEK_SET), 0);
    check("SRQ_LIBC_STDIO_040: it is there", ftell(stream), 0);
    (void) fputs("-2", stream);
    check("  but the bytes go to the end", ftell(stream), 7);
    check("  closed", fclose(stream), 0);
    check_file("SRQ_LIBC_STDIO_032: the file", path, "old-1-2");

    stream = fopen(path, "a+");
    check("SRQ_LIBC_STDIO_044: this one begins at the start", ftell(stream), 0);
    check("  it reads there", fgetc(stream), (int) 'o');
    (void) fputs("-3", stream);
    check("SRQ_LIBC_STDIO_040: behind the new bytes", ftell(stream), 9);
    check("SRQ_LIBC_STDIO_036: nothing is there", fgetc(stream), EOF);
    (void) fseek(stream, -1, SEEK_CUR);
    check("  but before", fgetc(stream), (int) '3');
    check("  closed", fclose(stream), 0);
    check_file("SRQ_LIBC_STDIO_032: the file", path, "old-1-2-3");
    (void) unlink(path);
}

void test_position(void)
{
    test_reading();
    test_far();
    test_behind();
    test_update();
    test_append();
}
