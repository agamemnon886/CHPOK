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
	read(), write(), lseek(), ftruncate() and fsync().

	MISRA C:2025 Rule 11.6 deviation (this file): the test needs an address
	that the partition may not use.
*/

#include <limits.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

// How many bytes the file has, and the places that it is written at.
#define SIZE 3000
#define FAR 5000
// The size of the volume small.
#define SMALL_SIZE (4 * BLOCK)
// An address that the partition may not use, and a place that no file has.
#define BAD_ADDRESS ((void *) 0x10U)
#define TOO_FAR 0x10000000
#define NO_WHENCE 9
// A number that no descriptor has.
#define NO_FILE 20

static uint8_t written[SMALL_SIZE * 2];
static uint8_t received[SMALL_SIZE * 2];

static void fill(void)
{
    uint32_t value = 1U;

    for (size_t i = 0U; i < sizeof(written); i++) {
        // A simple generator of numbers that look random.
        value = (value * 1103515245U) + 12345U;
        written[i] = (uint8_t) (value >> 16U);
    }
}

static int64_t length_of(int fildes)
{
    struct stat status = { .st_size = -1 };

    (void) fstat(fildes, &status);
    return status.st_size;
}

// How many bytes of a part of in are not 0.
static int64_t count_bytes(size_t from, size_t to)
{
    int64_t count = 0;

    for (size_t i = from; i < to; i++) {
        if (received[i] != 0U) {
            count++;
        }
    }

    return count;
}

static void test_offset(int fildes)
{
    check("SRQ_LIBC_FILE_012: write()", write(fildes, written, SIZE), SIZE);
    check("SRQ_LIBC_FILE_013: where the next one begins",
          lseek(fildes, 0, SEEK_CUR), SIZE);
    check("SRQ_LIBC_FILE_011: read() at the end", read(fildes, received, SIZE),
          0);
    check("SRQ_LIBC_FILE_013: to the start", lseek(fildes, 0, SEEK_SET), 0);
    check("SRQ_LIBC_FILE_011: a part", read(fildes, received, 1100U), 1100);
    check("  the next part", read(fildes, &received[1100], 1100U), 1100);
    check("  more than there is", read(fildes, &received[2200], SIZE),
          SIZE - 2200);
    check("  all bytes are the same", memcmp(received, written, SIZE), 0);
    check("  no bytes", read(fildes, received, 0U), 0);

    check("SRQ_LIBC_FILE_013: before the end", lseek(fildes, -100, SEEK_END),
          SIZE - 100);
    check("  back from there", lseek(fildes, -900, SEEK_CUR), SIZE - 1000);
    check("  before the start", error_of(lseek(fildes, -1, SEEK_SET)), EINVAL);
    check("  before the start from there",
          error_of(lseek(fildes, -SIZE, SEEK_CUR)), EINVAL);
    check("  too far", error_of(lseek(fildes, LLONG_MAX, SEEK_CUR)),
          EOVERFLOW);
    check("  from nowhere", error_of(lseek(fildes, 0, NO_WHENCE)), EINVAL);
    check("  the offset stays after an error", lseek(fildes, 0, SEEK_CUR),
          SIZE - 1000);
    check("  as far as possible", lseek(fildes, LLONG_MAX, SEEK_SET),
          LLONG_MAX);
    check("SRQ_LIBC_FILE_011: there is nothing", read(fildes, received, 1U), 0);
    check("SRQ_LIBC_FILE_012: nothing can be there",
          error_of(write(fildes, written, 1U)), EFBIG);
}

static void test_holes(int fildes)
{
    check("SRQ_LIBC_FILE_013: the next data", lseek(fildes, 10, SEEK_DATA), 10);
    check("  the first data", lseek(fildes, -10, SEEK_DATA), 0);
    check("  the next hole", lseek(fildes, 10, SEEK_HOLE), SIZE);
    check("  the first hole", lseek(fildes, -10, SEEK_HOLE), SIZE);
    check("  no data behind the end", error_of(lseek(fildes, SIZE, SEEK_DATA)),
          ENXIO);
    check("  no hole behind it", error_of(lseek(fildes, SIZE, SEEK_HOLE)),
          ENXIO);

    check("  behind the end", lseek(fildes, FAR, SEEK_SET), FAR);
    check("  the file has the same size", length_of(fildes), SIZE);
    check("SRQ_LIBC_FILE_012: write() there", write(fildes, written, 10U), 10);
    check("  the size", length_of(fildes), FAR + 10);
    (void) memset(received, 1, sizeof(received));
    (void) lseek(fildes, 0, SEEK_SET);
    check("SRQ_LIBC_FILE_011: all of it",
          read(fildes, received, sizeof(received)), FAR + 10);
    check("  between both parts there are zeros", count_bytes(SIZE, FAR), 0);
    check("  the last part", memcmp(&received[FAR], written, 10U), 0);
}

static void test_ftruncate(int fildes)
{
    const int reading = open("/work/f", O_RDONLY);

    (void) lseek(fildes, 2000, SEEK_SET);
    check("SRQ_LIBC_FILE_002: a shorter file", error_of(ftruncate(fildes, 100)),
          0);
    check("  its size", length_of(fildes), 100);
    check("  the offset stays", lseek(fildes, 0, SEEK_CUR), 2000);
    check("  a longer one", error_of(ftruncate(fildes, 200)), 0);
    check("  its size", length_of(fildes), 200);
    (void) memset(received, 1, sizeof(received));
    (void) lseek(fildes, 0, SEEK_SET);
    check("SRQ_LIBC_FILE_011: all of it",
          read(fildes, received, sizeof(received)), 200);
    check("SRQ_LIBC_FILE_002: the new part has zeros", count_bytes(100, 200),
          0);
    check("  a negative size", error_of(ftruncate(fildes, -1)), EINVAL);
    check("  a size that no file can have",
          error_of(ftruncate(fildes, TOO_FAR)), EFBIG);
    check("  a file that is open for reading",
          error_of(ftruncate(reading, 0)), EBADF);
    check("  the size stays", length_of(fildes), 200);
    (void) close(reading);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(fildes)), 0);
}

static void test_bad_arguments(int fildes)
{
    struct stat status;

    check("SRQ_LIBC_FILE_011: to an address that isn't the partition's",
          error_of(read(fildes, BAD_ADDRESS, 1U)), EFAULT);
    check("SRQ_LIBC_FILE_012: from such an address",
          error_of(write(fildes, BAD_ADDRESS, 1U)), EFAULT);
    check("  to the console", error_of(write(STDOUT_FILENO, BAD_ADDRESS, 1U)),
          EFAULT);
    check("SRQ_LIBC_FILE_011: a descriptor that isn't open",
          error_of(read(NO_FILE, received, 1U)), EBADF);
    check("SRQ_LIBC_FILE_012: write()", error_of(write(NO_FILE, written, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_013: lseek()", error_of(lseek(NO_FILE, 0, SEEK_SET)),
          EBADF);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(NO_FILE)), EBADF);
    check("SRQ_LIBC_FILE_002: ftruncate()", error_of(ftruncate(NO_FILE, 0)),
          EBADF);
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(NO_FILE, &status)),
          EBADF);
}

// A volume that has no room for what is written.
static void test_no_room(void)
{
    const int fildes = open("/small/f", O_RDWR | O_CREAT, S_IRWXU);
    int other;

    check("SRQ_LIBC_FILE_012: more than there is room for",
          write(fildes, written, sizeof(written)), SMALL_SIZE);
    check("SRQ_LIBC_FILE_013: where the next one begins",
          lseek(fildes, 0, SEEK_CUR), SMALL_SIZE);
    check("SRQ_LIBC_FILE_012: one more byte",
          error_of(write(fildes, written, 1U)), ENOSPC);
    check("SRQ_LIBC_FILE_013: the offset stays", lseek(fildes, 0, SEEK_CUR),
          SMALL_SIZE);
    (void) lseek(fildes, 0, SEEK_SET);
    check("SRQ_LIBC_FILE_011: what has been written",
          read(fildes, received, sizeof(received)), SMALL_SIZE);
    check("  it is the first part", memcmp(received, written, SMALL_SIZE), 0);

    // A file whose name is removed is there until it is closed.
    check("SRQ_LIBC_FILE_019: unlink() of an open file",
          error_of(unlink("/small/f")), 0);
    check("  its name isn't there any more", try_open("/small/f", O_RDONLY, 0U),
          ENOENT);
    (void) lseek(fildes, 0, SEEK_SET);
    check("  it can still be read", read(fildes, received, 10U), 10);
    (void) close(fildes);
    other = creat("/small/g", S_IRWXU);
    check("SRQ_LIBC_FILE_010: then the volume has room again",
          error_of(ftruncate(other, SMALL_SIZE)), 0);
    check("SRQ_LIBC_FILE_002: not more than before",
          error_of(ftruncate(other, SMALL_SIZE + 1)), EFBIG);
    (void) close(other);
    (void) unlink("/small/g");
}

void test_contents(void)
{
    const int fildes = open("/work/f", O_RDWR | O_CREAT, S_IRWXU);

    fill();
    test_offset(fildes);
    test_holes(fildes);
    test_ftruncate(fildes);
    test_bad_arguments(fildes);
    (void) close(fildes);
    (void) unlink("/work/f");
    test_no_room();
}
