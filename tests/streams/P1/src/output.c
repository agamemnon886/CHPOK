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
	Test of the streams, partition P1: the functions that write, and the
	buffer.

	MISRA C:2025 Rule 11.5 deviation (this file): mmap() gives the address
	of the shared memory as a pointer to void.

	MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this file): the result
	of ftell() is checked, which also tells whether it has failed.
*/

#include <sys/mman.h>
#include "../../checks.h"
#include "tests.h"

// The size of the blocks that these checks write.
#define BLOCK 1000U
// The size of an object in the checks of a full volume.
#define OBJECT 100U

static char bytes[BLOCK];

// A stream that fopen() has opened writes when its buffer is full.
static void test_buffer(void)
{
    const char *const path = "/work/out";
    FILE *stream = fopen(path, "w");

    check("SRQ_LIBC_STDIO_014: fputs()", fputs("abc", stream), 0);
    check("SRQ_LIBC_STDIO_041: the bytes are in the buffer", size_of(path), 0);
    check("SRQ_LIBC_STDIO_016: fflush()", fflush(stream), 0);
    check_file("  they are in the file", path, "abc");
    check("SRQ_LIBC_STDIO_002: fprintf()", fprintf(stream, "%03d", 7), 3);
    check("SRQ_LIBC_STDIO_011: putc()", putc('!', stream), (int) '!');
    check_file("  not yet", path, "abc");
    check("SRQ_LIBC_STDIO_034: fclose()", fclose(stream), 0);
    check_file("  they are written", path, "abc007!");

    stream = fopen(path, "w");
    check("SRQ_LIBC_STDIO_015: a byte less than the buffer has",
          (int64_t) fwrite(bytes, 1U, BUFSIZ - 1U, stream),
          (int64_t) BUFSIZ - 1);
    check("  they are in the buffer", size_of(path), 0);
    check("  the last one", fputc((int) (uint8_t) bytes[BUFSIZ - 1U], stream),
          (int) (uint8_t) bytes[BUFSIZ - 1U]);
    check("  it is full, and written", size_of(path), (int64_t) BUFSIZ);
    check("  more than one buffer",
          (int64_t) fwrite(&bytes[BUFSIZ], BLOCK - BUFSIZ, 1U, stream), 1);
    check("  only full ones are written", size_of(path),
          (int64_t) ((BLOCK / BUFSIZ) * BUFSIZ));
    check("  the rest with fclose()", fclose(stream), 0);
    check("  then all is there", size_of(path), (int64_t) BLOCK);
    (void) unlink(path);
}

// setvbuf() and setbuf().
static void test_setvbuf(void)
{
    static char array[8];
    static char large[BUFSIZ];
    const char *const path = "/work/mode";
    FILE *stream = fopen(path, "w");

    check("SRQ_LIBC_STDIO_018: line buffered",
          setvbuf(stream, NULL, _IOLBF, 0U), 0);
    (void) fputs("one\ntwo", stream);
    check_file("  up to the newline", path, "one\n");
    (void) fputs("\nthree", stream);
    check_file("  and the next one", path, "one\ntwo\n");
    (void) fputc('\n', stream);
    check_file("  with fputc()", path, "one\ntwo\nthree\n");
    check("  several lines at once",
          (int64_t) fwrite("4\n5\n6", 1U, 5U, stream), 5);
    check_file("  but not the last one", path, "one\ntwo\nthree\n4\n5\n");

    check("SRQ_LIBC_STDIO_018: unbuffered",
          setvbuf(stream, NULL, _IONBF, 0U), 0);
    check_file("  what was there is written", path,
               "one\ntwo\nthree\n4\n5\n6");
    (void) fputs("x", stream);
    (void) fputc('y', stream);
    check("  fwrite()", (int64_t) fwrite("z", 1U, 1U, stream), 1);
    check_file("  at once", path, "one\ntwo\nthree\n4\n5\n6xyz");

    check("SRQ_LIBC_STDIO_018: with an array",
          setvbuf(stream, array, _IOFBF, sizeof(array)), 0);
    (void) fputs("1234567", stream);
    check_true("  the stream uses it", has_bytes(array, "1234567", 7U));
    check_file("  it isn't full", path, "one\ntwo\nthree\n4\n5\n6xyz");
    (void) fputs("890", stream);
    check_file("  now it was", path, "one\ntwo\nthree\n4\n5\n6xyz12345678");
    check_true("  the rest is there again", has_bytes(array, "90", 2U));
    check("SRQ_LIBC_STDIO_018: an array without a byte",
          setvbuf(stream, array, _IOFBF, 0U), 0);
    (void) memset(array, 0, sizeof(array));
    (void) fputs("X", stream);
    check("  isn't used", (int64_t) array[0], 0);
    setbuf(stream, large);
    (void) fputs("large", stream);
    check_true("SRQ_LIBC_STDIO_019: setbuf()", has_bytes(large, "large", 5U));
    errno = 0;
    check("SRQ_LIBC_STDIO_018: no such mode", setvbuf(stream, NULL, 4, 0U), -1);
    check_error("  EINVAL", EINVAL);
    check("  closed", fclose(stream), 0);
    check_file("  nothing is lost", path,
               "one\ntwo\nthree\n4\n5\n6xyz1234567890Xlarge");

    // The next stream at this place doesn't use the array any more.
    stream = fopen(path, "w");
    (void) memset(large, 0, sizeof(large));
    (void) fputs("other", stream);
    check("SRQ_LIBC_STDIO_034: it has its own buffer", (int64_t) large[0], 0);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// The kernel takes no bytes for the console from shared memory.
static void test_console(char *memory, size_t size)
{
    int result;
    int error;
    int is_failed;

    (void) setvbuf(stdout, memory, _IOFBF, size);
    (void) fputs("lost", stdout);
    errno = 0;
    result = fflush(stdout);
    error = errno;
    is_failed = ferror(stdout);
    clearerr(stdout);
    (void) setvbuf(stdout, NULL, _IONBF, 0U);
    check("SRQ_LIBC_STDIO_016: the console refuses the bytes", result, EOF);
    check("  EFAULT", error, EFAULT);
    check("  the error indicator", is_failed, 1);
}

// Objects that can't be, and a place from which the kernel takes no bytes.
static void test_objects(void)
{
    const char *const path = "/work/objects";
    const int fildes = shm_open("/object", O_RDWR | O_CREAT, S_IRWXU);
    char *memory;
    FILE *stream = fopen(path, "w");

    check("SRQ_LIBC_STDIO_015: no object",
          (int64_t) fwrite(bytes, 0U, 1U, stream), 0);
    check("  nor here", (int64_t) fwrite(bytes, 1U, 0U, stream), 0);
    check("  that is no error", ferror(stream), 0);
    errno = 0;
    check("  too large for the memory",
          (int64_t) fwrite(bytes, (SIZE_MAX / 2U) + 1U, 2U, stream), 0);
    check_error("  EINVAL", EINVAL);
    check("  that is one", ferror(stream), 1);
    clearerr(stream);
    check("  the largest product is none",
          (int64_t) fwrite(bytes, 2U, 3U, stream), 3);

    check("  an object", ftruncate(fildes, 16), 0);
    memory = mmap(NULL, 16U, PROT_READ | PROT_WRITE, MAP_SHARED, fildes, 0);
    (void) memcpy(memory, "shared", 6U);
    check("SRQ_LIBC_STDIO_015: from shared memory",
          (int64_t) fwrite(memory, 6U, 1U, stream), 1);
    check("  closed", fclose(stream), 0);
    check("  all bytes", size_of(path), 12);
    test_console(memory, 16U);

    stream = fopen(path, "r");
    check("SRQ_LIBC_STDIO_039: to them", fseek(stream, 6, SEEK_SET), 0);
    (void) memset(memory, 0, 16U);
    check("SRQ_LIBC_STDIO_038: into shared memory",
          (int64_t) fread(memory, 1U, 16U, stream), 6);
    check_true("  the bytes", has_bytes(memory, "shared", 7U));
    check("  closed", fclose(stream), 0);
    (void) close(fildes);
    (void) unlink(path);
}

// Fills a volume without a stream. Returns how many bytes it has taken.
static int64_t fill_volume(const char *path)
{
    const int fildes = open(path, O_WRONLY | O_CREAT, S_IRWXU);
    int64_t size = 0;
    ssize_t count = 1;

    while (count > 0) {
        count = write(fildes, bytes, sizeof(bytes));
        if (count > 0) {
            size += count;
        }
    }
    (void) close(fildes);

    return size;
}

// Makes a file shorter, without a stream.
static int truncate_to(const char *path, int64_t size)
{
    const int fildes = open(path, O_WRONLY);
    const int result = ftruncate(fildes, size);

    (void) close(fildes);

    return result;
}

// An unbuffered stream tells exactly which objects are in the file.
static void test_full_unbuffered(int64_t room)
{
    const char *const path = "/small/file";
    const int64_t objects = room / (int64_t) OBJECT;
    FILE *stream = fopen(path, "w");

    (void) setvbuf(stream, NULL, _IONBF, 0U);
    errno = 0;
    for (int64_t i = 0; i < objects; i++) {
        (void) fwrite(bytes, OBJECT, 1U, stream);
    }
    check("SRQ_LIBC_STDIO_015: all objects that have room", ferror(stream), 0);
    check("  the next one has none",
          (int64_t) fwrite(bytes, OBJECT, 1U, stream), 0);
    check_error("  ENOSPC", ENOSPC);
    check("SRQ_LIBC_STDIO_020: ferror()", ferror(stream), 1);
    check("SRQ_LIBC_STDIO_040: where the file ends", ftell(stream), room);
    check("  this is its size", size_of(path), room);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);

    stream = fopen(path, "w");
    (void) setvbuf(stream, NULL, _IONBF, 0U);
    check("SRQ_LIBC_STDIO_015: in one call",
          (int64_t) fwrite(bytes, OBJECT, BLOCK / OBJECT, stream),
          (int64_t) (BLOCK / OBJECT));
    while (ferror(stream) == 0) {
        (void) fwrite(bytes, 1U, BLOCK, stream);
    }
    check("  the file is full", size_of(path), room);
    errno = 0;
    check("  fputc()", fputc('x', stream), EOF);
    check_error("  ENOSPC", ENOSPC);
    check("  fputs()", fputs("x", stream), EOF);
    check("  fprintf()", fprintf(stream, "x"), -1);
    errno = 0;
    check("  the error is over", fflush(stream), 0);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// A string that is longer than the buffer of a stream.
static const char *long_text(void)
{
    static char text[BUFSIZ + 2U];

    (void) memset(text, (int) 'x', sizeof(text) - 1U);

    return text;
}

// A buffer that the volume has no room for is lost.
static void test_full_buffered(int64_t room)
{
    const char *const path = "/small/file";
    const int64_t fits = (room / (int64_t) OBJECT) * (int64_t) OBJECT;
    FILE *stream = fopen(path, "w");
    int64_t count = 0;
    size_t n = 1U;

    errno = 0;
    while (n > 0U) {
        n = fwrite(bytes, OBJECT, 3U, stream);
        count += (int64_t) n;
    }
    check_error("SRQ_LIBC_STDIO_045: ENOSPC", ENOSPC);
    check("  the error indicator", ferror(stream), 1);
    check("  the file is full", size_of(path), room);
    check("SRQ_LIBC_STDIO_040: where the file ends", ftell(stream), room);
    check_true("SRQ_LIBC_STDIO_015: some objects were in the buffer",
               (count * (int64_t) OBJECT) >= fits);
    errno = 0;
    check("SRQ_LIBC_STDIO_045: nothing is left to write", fflush(stream), 0);
    check("  not for the file either", size_of(path), room);
    clearerr(stream);
    check("SRQ_LIBC_STDIO_022: clearerr()", ferror(stream), 0);

    (void) fputs("more", stream);
    check("SRQ_LIBC_STDIO_016: fflush()", fflush(stream), EOF);
    check_error("  ENOSPC", ENOSPC);
    check("  the error indicator", ferror(stream), 1);
    (void) fputs("more", stream);
    check("SRQ_LIBC_STDIO_018: setvbuf()", setvbuf(stream, NULL, _IONBF, 0U),
          -1);
    check_error("  ENOSPC", ENOSPC);
    (void) fputs("more", stream);
    check("SRQ_LIBC_STDIO_039: fseek()", fseek(stream, 0, SEEK_SET), -1);
    check_error("  ENOSPC", ENOSPC);
    check("  the stream is where it was", ftell(stream), room);
    check("SRQ_LIBC_STDIO_002: fprintf()", fprintf(stream, "%0600d", 1), -1);
    check_error("  ENOSPC", ENOSPC);
    check("SRQ_LIBC_STDIO_014: fputs()", fputs(long_text(), stream), EOF);
    check_error("  ENOSPC", ENOSPC);
    (void) fputs("more", stream);
    check("SRQ_LIBC_STDIO_034: fclose()", fclose(stream), EOF);
    check_error("  ENOSPC", ENOSPC);
    check("  the file is full", size_of(path), room);
    (void) unlink(path);
}

/*
	In a full volume, the kernel takes bytes for several blocks only in
	parts: the stream has to go on with the next ones.
*/
static void test_full_parts(int64_t room)
{
    static char buffer[3U * BLOCK];
    static char copy[2U * BLOCK];
    const char *const path = "/small/file";
    FILE *stream;

    (void) fill_volume(path);
    stream = fopen(path, "r+");
    (void) setvbuf(stream, buffer, _IOFBF, sizeof(buffer));
    (void) fputc('!', stream);
    (void) fwrite(bytes, 1U, BLOCK, stream);
    (void) fwrite(bytes, 1U, BLOCK, stream);
    check("SRQ_LIBC_STDIO_016: over several blocks", fflush(stream), 0);
    (void) fseek(stream, 0, SEEK_SET);
    check("  the first byte", fgetc(stream), (int) '!');
    (void) fread(copy, 1U, sizeof(copy), stream);
    check_true("  the others", is_filled(copy, BLOCK, 0U) &&
               is_filled(&copy[BLOCK], BLOCK, 0U));
    check("  closed", fclose(stream), 0);
    check("  the file is as long as before", size_of(path), room);
    (void) unlink(path);
}

// What is in the buffer has to be written before the stream can read.
static void test_full_update(void)
{
    const char *const path = "/small/file";
    FILE *stream;

    (void) fill_volume(path);
    stream = fopen(path, "r+");
    (void) fseek(stream, 0, SEEK_END);
    (void) fputs("more", stream);
    errno = 0;
    check("SRQ_LIBC_STDIO_036: no byte behind a failed write", fgetc(stream),
          EOF);
    check_error("  ENOSPC", ENOSPC);
    check("  the error indicator", ferror(stream), 1);
    check("  not the end", feof(stream), 0);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// How many objects of a call are in the file if a part of them had room.
static void test_full_part(int64_t room)
{
    const char *const path = "/small/file";
    FILE *stream;

    (void) fill_volume(path);
    check("  50 bytes before the end", truncate_to(path, room - 50), 0);
    stream = fopen(path, "a");
    check("  20 bytes are in the buffer",
          (int64_t) fwrite(bytes, 20U, 1U, stream), 1);
    errno = 0;
    check("SRQ_LIBC_STDIO_015: 2 of 60 objects have room",
          (int64_t) fwrite(bytes, 15U, 60U, stream), 2);
    check_error("  ENOSPC", ENOSPC);
    check("  the file is full", size_of(path), room);
    check("  closed", fclose(stream), 0);

    // Here, the lost bytes are also those of the call before.
    check("  10 bytes before the end", truncate_to(path, room - 10), 0);
    stream = fopen(path, "a");
    check("  20 bytes are in the buffer",
          (int64_t) fwrite(bytes, 20U, 1U, stream), 1);
    errno = 0;
    check("SRQ_LIBC_STDIO_015: none of these objects has room",
          (int64_t) fwrite(bytes, 1U, BUFSIZ, stream), 0);
    check_error("  ENOSPC", ENOSPC);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);

    // In a line buffered stream, the newline is written with the line.
    (void) fill_volume(path);
    check("  3 bytes before the end", truncate_to(path, room - 3), 0);
    stream = fopen(path, "a");
    (void) setvbuf(stream, NULL, _IOLBF, 0U);
    check("SRQ_LIBC_STDIO_015: 3 bytes of a line",
          (int64_t) fwrite("12345\n", 1U, 6U, stream), 3);
    check_error("  ENOSPC", ENOSPC);
    check("SRQ_LIBC_STDIO_010: the newline", fputc('\n', stream), EOF);
    check_error("  ENOSPC", ENOSPC);
    check("  closed", fclose(stream), 0);
    (void) unlink(path);
}

// The application closes the descriptor of a stream itself.
static void test_output_gone(void)
{
    const char *const path = "/work/gone";
    FILE *stream = fopen(path, "w");

    check("  the descriptor is closed", close(fileno(stream)), 0);
    check("  the buffer takes bytes", fputs("x", stream), 0);
    errno = 0;
    check("SRQ_LIBC_STDIO_016: fflush()", fflush(stream), EOF);
    check_error("  EBADF", EBADF);
    check("SRQ_LIBC_STDIO_034: fclose()", fclose(stream), EOF);
    check_error("  EBADF", EBADF);
    check("  the file is empty", size_of(path), 0);
    (void) unlink(path);
}

void test_output(void)
{
    int64_t room;

    fill(bytes, sizeof(bytes));
    test_buffer();
    test_setvbuf();
    test_objects();
    room = fill_volume("/small/file");
    (void) unlink("/small/file");
    test_full_unbuffered(room);
    test_full_buffered(room);
    test_full_parts(room);
    test_full_update();
    test_full_part(room);
    test_output_gone();
}
