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
	stat() and fstat().

	MISRA C:2025 Rule 21.10 deviation (this file): the test uses the
	calendar time of <time.h>.
*/

#include <sys/mman.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

#define SECOND 1000000000LL
#define OBJECT_SIZE 100

static int64_t nsecs_of(struct timespec value)
{
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

static int64_t calendar(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_REALTIME, &value);
    return nsecs_of(value);
}

static bool is_between(struct timespec value, int64_t from, int64_t to)
{
    return (nsecs_of(value) >= from) && (nsecs_of(value) <= to);
}

static bool is_same(const struct stat *one, const struct stat *other)
{
    return (one->st_dev == other->st_dev) && (one->st_ino == other->st_ino);
}

// Whether both tell the same about the same file.
static bool is_equal(const struct stat *one, const struct stat *other)
{
    return is_same(one, other) && (one->st_mode == other->st_mode) &&
           (one->st_nlink == other->st_nlink) &&
           (one->st_uid == other->st_uid) && (one->st_gid == other->st_gid) &&
           (one->st_size == other->st_size) &&
           (nsecs_of(one->st_atim) == nsecs_of(other->st_atim)) &&
           (nsecs_of(one->st_mtim) == nsecs_of(other->st_mtim)) &&
           (nsecs_of(one->st_ctim) == nsecs_of(other->st_ctim));
}

static void test_file(void)
{
    struct stat one;
    struct stat other;
    int64_t before = calendar();
    int fildes;

    create("/work/f", "12345");
    fildes = open("/work/f", O_RDONLY);
    check("SRQ_LIBC_FILE_004: stat() of a file",
          error_of(stat("/work/f", &one)), 0);
    check_true("  its type", S_ISREG(one.st_mode));
    check("  its permissions", one.st_mode & ~S_IFMT, S_IRUSR | S_IWUSR);
    check("  its size", one.st_size, 5);
    check("  the number of its names", one.st_nlink, 1);
    check("  its user", one.st_uid, 0);
    check("  its group", one.st_gid, 0);
    check_true("  when it was written",
               is_between(one.st_mtim, before, calendar()));
    check_true("  when its status changed",
               is_between(one.st_ctim, before, calendar()));
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(fildes, &other)), 0);
    check_true("  it tells the same", is_equal(&one, &other));
    before = calendar();
    (void) read(fildes, &other, 1U);
    (void) fstat(fildes, &one);
    check_true("SRQ_LIBC_FILE_004: when it was read",
               is_between(one.st_atim, before, calendar()));
    (void) close(fildes);

    (void) link("/work/f", "/work/g");
    (void) stat("/work/g", &other);
    check_true("  another name of the same file", is_same(&one, &other));
    check("  the number of its names", other.st_nlink, 2);
    check_true("  its status has changed",
               nsecs_of(other.st_ctim) > nsecs_of(one.st_ctim));
    check_true("  but not its contents",
               nsecs_of(other.st_mtim) == nsecs_of(one.st_mtim));
    create("/work/h", "");
    (void) stat("/work/h", &other);
    check_true("  another file", !is_same(&one, &other));
    create("/small/f", "");
    (void) stat("/small/f", &other);
    check_true("  on another device", one.st_dev != other.st_dev);
    check_true("  its number there", other.st_ino != 0U);
    fildes = open("/small/f", O_RDONLY);
    (void) fstat(fildes, &one);
    check_true("  fstat() tells the same", is_equal(&one, &other));
    (void) close(fildes);
    check("  a file that isn't there", error_of(stat("/work/i", &one)),
          ENOENT);
    check("  an empty path", error_of(stat("", &one)), ENOENT);
    check("  a file with a slash", error_of(stat("/work/f/", &one)), ENOTDIR);
}

static void test_directory(void)
{
    struct stat one;
    struct stat other;
    int fildes;

    (void) mkdir("/work/d", S_IRWXU);
    check("SRQ_LIBC_FILE_004: stat() of a directory",
          error_of(stat("/work/d/", &one)), 0);
    check_true("  its type", S_ISDIR(one.st_mode));
    check("  its permissions", one.st_mode & ~S_IFMT, S_IRWXU);
    fildes = open("/work/d", O_RDONLY);
    (void) fstat(fildes, &other);
    check_true("SRQ_LIBC_FILE_015: fstat()", is_same(&one, &other));
    (void) close(fildes);
    check("SRQ_LIBC_FILE_004: a volume", error_of(stat("/work", &one)), 0);
    check_true("  it is a directory", S_ISDIR(one.st_mode));
    check_true("  its number on its device", one.st_ino != 0U);
    check("  the root directory", error_of(stat("/", &one)), 0);
    check_true("  it is a directory", S_ISDIR(one.st_mode));
    check("  its permissions", one.st_mode & ~S_IFMT,
          S_IRUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
    fildes = open("/", O_RDONLY);
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(fildes, &other)), 0);
    check_true("  it tells the same", is_equal(&one, &other));
    (void) close(fildes);
}

// A name in the root directory that is too long for an object.
#define LONG_NAME "/a-name-with-more-than-thirty-bytes"

// A shared memory object: for stat(), it is a file in the root directory.
static void test_object(void)
{
    struct stat one;
    struct stat other;
    int fildes;

    check("SRQ_LIBC_FILE_004: an object that isn't there",
          error_of(stat("/object", &one)), ENOENT);
    check("  a name that no object can have",
          error_of(stat(LONG_NAME, &one)), ENOENT);
    (void) umask(S_IRWXO);
    fildes = shm_open("/object", O_RDWR | O_CREAT,
                      S_IRWXU | S_IRWXG | S_IRWXO);
    (void) umask(0U);
    check("SRQ_LIBC_FILE_001: shm_open()", error_of(fildes), 0);
    check("SRQ_LIBC_FILE_002: ftruncate()",
          error_of(ftruncate(fildes, OBJECT_SIZE)), 0);
    check("SRQ_LIBC_FILE_004: stat() of it", error_of(stat("/object", &one)),
          0);
    check_true("  its type", S_TYPEISSHM(&one));
    check("  its size", one.st_size, OBJECT_SIZE);
    check("SRQ_LIBC_FILE_025: its permissions, without those of umask()",
          one.st_mode & ~S_IFMT, S_IRWXU | S_IRWXG);
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(fildes, &other)), 0);
    check_true("  it tells the same", is_equal(&one, &other));
    check("SRQ_LIBC_FILE_004: a relative path", error_of(stat("object", &one)),
          0);
    check("  with a slash", error_of(stat("/object/", &one)), ENOTDIR);
    check("  a path through it", error_of(stat("/object/f", &one)), ENOTDIR);
    check("SRQ_LIBC_FILE_016: access()",
          error_of(access("/object", R_OK | W_OK)), 0);
    check("SRQ_LIBC_FILE_023: chdir()", error_of(chdir("/object")), ENOTDIR);
    check("SRQ_LIBC_FILE_008: open() doesn't open it",
          try_open("/object", O_RDWR, 0U), ENOENT);
    check("SRQ_LIBC_FILE_011: read()", error_of(read(fildes, &other, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_012: write()", error_of(write(fildes, &other, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_013: lseek()", error_of(lseek(fildes, 0, SEEK_SET)),
          ESPIPE);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(fildes)), EINVAL);
    check("SRQ_LIBC_FILE_010: close()", error_of(close(fildes)), 0);
    check("  it is closed", error_of(fstat(fildes, &other)), EBADF);
    check("  the object is still there", error_of(stat("/object", &one)), 0);
}

void test_status(void)
{
    test_file();
    test_directory();
    test_object();
    check("  all files are removed", error_of(unlink("/work/f")) +
                                         error_of(unlink("/work/g")) +
                                         error_of(unlink("/work/h")) +
                                         error_of(unlink("/small/f")) +
                                         error_of(rmdir("/work/d")), 0);
}
