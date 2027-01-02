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

// open(), creat(), close() and umask().

#include <limits.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

// All flags that do nothing for a file on a volume.
#define OTHER_FLAGS \
    (O_CLOEXEC | O_CLOFORK | O_DSYNC | O_NOCTTY | O_NOFOLLOW | O_NONBLOCK | \
     O_RSYNC | O_SYNC | O_TTY_INIT)
// A flag that open() doesn't know.
#define NO_FLAG 0x1000000
// The first descriptor that isn't one of the standard streams.
#define FIRST 3
#define ALL_BITS 07777U

static mode_t mode_of(const char *path)
{
    struct stat status = { .st_mode = 0U };

    (void) stat(path, &status);
    return status.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
}

static int64_t size_of(const char *path)
{
    struct stat status = { .st_size = -1 };

    (void) stat(path, &status);
    return status.st_size;
}

static void test_descriptors(void)
{
    int fildes[OPEN_MAX];
    int count = 0;

    check("SRQ_LIBC_FILE_008: a file that isn't there",
          try_open("/work/f", O_RDWR, 0U), ENOENT);
    fildes[0] = open("/work/f", O_RDWR | O_CREAT, S_IRWXU);
    fildes[1] = open("/work/f", O_RDONLY);
    check("SRQ_LIBC_FILE_005: the first descriptor", fildes[0], FIRST);
    check("  the second one", fildes[1], FIRST + 1);
    check("SRQ_LIBC_FILE_010: close()", error_of(close(fildes[0])), 0);
    check("  the descriptor is closed", error_of(close(fildes[0])), EBADF);
    check("SRQ_LIBC_FILE_005: the lowest one is taken again",
          open("/work/f", O_RDONLY), FIRST);
    check("SRQ_LIBC_FILE_010: a negative number", error_of(close(-1)), EBADF);
    check("  a number that is too large", error_of(close(OPEN_MAX)), EBADF);

    // All the others, until there is none left.
    fildes[0] = FIRST;
    for (int i = 2; i < OPEN_MAX; i++) {
        fildes[i] = open("/work/f", O_RDONLY);
        if (fildes[i] >= 0) {
            count++;
        }
    }
    check("SRQ_LIBC_FILE_005: as many others can be open", count,
          (OPEN_MAX - FIRST) - 2);
    check("SRQ_LIBC_FILE_008: all descriptors are in use",
          try_open("/work/new", O_RDWR | O_CREAT, S_IRWXU), EMFILE);
    check("  no file is created then", error_of(access("/work/new", F_OK)),
          ENOENT);
    for (int i = 0; i < OPEN_MAX; i++) {
        if (fildes[i] >= 0) {
            count -= 1 + error_of(close(fildes[i]));
        }
    }
    check("SRQ_LIBC_FILE_010: all are closed", count, -2);
}

static void test_modes(void)
{
    check("SRQ_LIBC_FILE_025: umask() at first", umask(S_IWGRP | S_IWOTH), 0);
    check("SRQ_LIBC_FILE_008: a new file",
          try_open("/work/g", O_RDWR | O_CREAT, ALL_BITS), 0);
    check("  its permissions", mode_of("/work/g"),
          S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
    check("SRQ_LIBC_FILE_017: a new directory",
          error_of(mkdir("/work/d", ALL_BITS)), 0);
    check("  its permissions", mode_of("/work/d"),
          S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
    check("SRQ_LIBC_FILE_025: umask() gives the one before",
          umask(ALL_BITS), S_IWGRP | S_IWOTH);
    check("  only with the permission bits", umask(0U),
          S_IRWXU | S_IRWXG | S_IRWXO);
    check("SRQ_LIBC_FILE_008: a file that exists",
          try_open("/work/g", O_RDWR | O_CREAT, S_IRUSR), 0);
    check("  its permissions stay", mode_of("/work/g"),
          S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
    check("  with O_EXCL",
          try_open("/work/g", O_RDWR | O_CREAT | O_EXCL, S_IRUSR), EEXIST);
    check("  a new one with O_EXCL",
          try_open("/work/read", O_RDONLY | O_CREAT | O_EXCL, S_IRUSR), 0);
    check("  one that can only be read", try_open("/work/read", O_RDONLY, 0U),
          0);
    check("  for writing", try_open("/work/read", O_WRONLY, 0U), EACCES);
    check("  one that can only be written",
          try_open("/work/write", O_WRONLY | O_CREAT, S_IWUSR), 0);
    check("  for reading", try_open("/work/write", O_RDONLY, 0U), EACCES);
    check("  for both", try_open("/work/write", O_RDWR, 0U), EACCES);
    check("  to execute it", try_open("/work/write", O_EXEC, 0U), EACCES);
    check("  one that can be executed", try_open("/work/g", O_EXEC, 0U), 0);
}

static void test_access_modes(void)
{
    char byte = 'x';
    int fildes;

    create("/work/g", "12345");
    fildes = open("/work/g", O_RDONLY);
    check("SRQ_LIBC_FILE_012: a file that is open for reading",
          error_of(write(fildes, &byte, 1U)), EBADF);
    check("SRQ_LIBC_FILE_011: it can be read", read(fildes, &byte, 1U), 1);
    (void) close(fildes);
    fildes = open("/work/g", O_WRONLY);
    check("  one that is open for writing",
          error_of(read(fildes, &byte, 1U)), EBADF);
    check("SRQ_LIBC_FILE_012: it can be written", write(fildes, &byte, 1U), 1);
    (void) close(fildes);
    check_contents("SRQ_LIBC_FILE_008: the rest stays", "/work/g", "12345");
    fildes = open("/work/g", O_RDWR | O_TRUNC);
    check("  O_TRUNC removes the contents", size_of("/work/g"), 0);
    (void) close(fildes);

    create("/work/g", "12345");
    fildes = open("/work/g", O_RDWR | O_APPEND);
    check("  the offset with O_APPEND", lseek(fildes, 0, SEEK_CUR), 0);
    check("SRQ_LIBC_FILE_012: a write with O_APPEND",
          write(fildes, "67", 2U), 2);
    check("  the offset is at the end", lseek(fildes, 0, SEEK_CUR), 7);
    check("  it is set to the start", lseek(fildes, 0, SEEK_SET), 0);
    check("  nothing is written", write(fildes, "", 0U), 0);
    check("  the offset stays", lseek(fildes, 0, SEEK_CUR), 0);
    check("  another write", write(fildes, "89", 2U), 2);
    (void) close(fildes);
    check_contents("  both are at the end", "/work/g", "123456789");

    fildes = open("/work/g", O_RDWR | OTHER_FLAGS);
    check("SRQ_LIBC_FILE_032: all flags are known", error_of(fildes), 0);
    (void) close(fildes);
    check("SRQ_LIBC_FILE_008: a flag that is unknown",
          try_open("/work/g", O_RDWR | NO_FLAG, 0U), EINVAL);

    fildes = creat("/work/g", S_IRWXU);
    check("SRQ_LIBC_FILE_009: creat()", error_of(fildes), 0);
    check("  the file is empty", size_of("/work/g"), 0);
    check("  it can be written", write(fildes, "new", 3U), 3);
    check("  it can't be read", error_of(read(fildes, &byte, 1U)), EBADF);
    (void) close(fildes);
    fildes = creat("/work/h", S_IRUSR);
    check("  a new file", error_of(fildes), 0);
    check("  its permissions", mode_of("/work/h"), S_IRUSR);
    (void) close(fildes);
    check("  once more, without the permission",
          error_of(creat("/work/h", S_IRUSR)), EACCES);
    check("  a directory", error_of(creat("/work/d", S_IRWXU)), EISDIR);
}

static void test_directory_flags(void)
{
    char byte = 'x';
    int fildes;

    check("SRQ_LIBC_FILE_008: a directory for reading",
          try_open("/work/d", O_RDONLY, 0U), 0);
    check("  for writing", try_open("/work/d", O_WRONLY, 0U), EISDIR);
    check("  with O_CREAT", try_open("/work/d", O_RDONLY | O_CREAT, 0U),
          EISDIR);
    check("  with a slash, for writing", try_open("/work/d/", O_RDWR, 0U),
          EISDIR);
    check("  with O_DIRECTORY",
          try_open("/work/d", O_RDONLY | O_DIRECTORY, 0U), 0);
    check("  a file with O_DIRECTORY",
          try_open("/work/g", O_RDONLY | O_DIRECTORY, 0U), ENOTDIR);
    check("  for writing",
          try_open("/work/g", O_WRONLY | O_DIRECTORY, 0U), ENOTDIR);
    check("  a file with a slash", try_open("/work/g/", O_RDONLY, 0U),
          ENOTDIR);
    check("  with O_TRUNC", try_open("/work/g/", O_WRONLY | O_TRUNC, 0U),
          ENOTDIR);
    check_contents("  it is as before", "/work/g", "new");
    check("  a new file with a slash",
          try_open("/work/new/", O_RDWR | O_CREAT, S_IRWXU), ENOENT);
    check("  only to search in a directory",
          try_open("/work/d", O_SEARCH, 0U), 0);
    check("  one that is closed", error_of(mkdir("/work/closed", S_IRUSR)), 0);
    check("  for reading", try_open("/work/closed", O_RDONLY, 0U), 0);
    check("  only to search in it", try_open("/work/closed", O_SEARCH, 0U),
          EACCES);
    fildes = open("/work/d", O_SEARCH);
    check("SRQ_LIBC_FILE_011: one that is open for searching",
          error_of(read(fildes, &byte, 1U)), EBADF);
    (void) close(fildes);
    fildes = open("/work/d", O_RDONLY);
    check("  one that is open for reading",
          error_of(read(fildes, &byte, 1U)), EISDIR);
    check("SRQ_LIBC_FILE_012: it can't be written",
          error_of(write(fildes, &byte, 1U)), EBADF);
    (void) close(fildes);
}

// The root directory, which is on no volume.
static void test_root(void)
{
    char byte = 'x';
    const int fildes = open("/", O_RDONLY);

    check("SRQ_LIBC_FILE_008: the root directory", error_of(fildes), 0);
    check("SRQ_LIBC_FILE_011: read()", error_of(read(fildes, &byte, 1U)),
          EISDIR);
    check("SRQ_LIBC_FILE_012: write()", error_of(write(fildes, &byte, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_013: lseek()", lseek(fildes, 0, SEEK_END), 0);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(fildes)), 0);
    check("SRQ_LIBC_FILE_002: ftruncate()", error_of(ftruncate(fildes, 0)),
          EINVAL);
    check("SRQ_LIBC_FILE_010: close()", error_of(close(fildes)), 0);
    check("SRQ_LIBC_FILE_008: for writing", try_open("/", O_RDWR, 0U), EISDIR);
    check("  with O_CREAT", try_open("/", O_RDONLY | O_CREAT, 0U), EISDIR);
    check("  a file in it that isn't there", try_open("/new", O_RDWR, 0U),
          ENOENT);
    check("  a new file in it", try_open("/new", O_RDWR | O_CREAT, S_IRWXU),
          EROFS);
    check("  one in a directory that isn't there",
          try_open("/new/new", O_RDWR | O_CREAT, S_IRWXU), ENOENT);
}

static void test_full(void)
{
    check("SRQ_LIBC_FILE_008: a volume with three files",
          try_open("/small/1", O_RDWR | O_CREAT, S_IRWXU) +
              try_open("/small/2", O_RDWR | O_CREAT, S_IRWXU) +
              try_open("/small/3", O_RDWR | O_CREAT, S_IRWXU), 0);
    check("  the fourth one", try_open("/small/4", O_RDWR | O_CREAT, S_IRWXU),
          ENOSPC);
    check("  a directory", error_of(mkdir("/small/4", S_IRWXU)), ENOSPC);
    check("  another name of a file", error_of(link("/small/1", "/small/4")),
          ENOSPC);
    check("  they are removed", error_of(unlink("/small/1")) +
                                    error_of(unlink("/small/2")) +
                                    error_of(unlink("/small/3")), 0);
}

void test_open(void)
{
    test_descriptors();
    test_modes();
    test_access_modes();
    test_directory_flags();
    test_root();
    test_full();
    check("  all files are removed", error_of(unlink("/work/f")) +
                                         error_of(unlink("/work/g")) +
                                         error_of(unlink("/work/h")) +
                                         error_of(unlink("/work/read")) +
                                         error_of(unlink("/work/write")) +
                                         error_of(rmdir("/work/d")) +
                                         error_of(rmdir("/work/closed")), 0);
}
