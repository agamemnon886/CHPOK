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

// The functions of <dirent.h>.

#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

// More names than any directory of the test has.
#define MANY 20

/*
	Reads all names that are left in a directory, and checks them. want has
	a slash before and behind each one, in any order.
*/
static void check_names(const char *name, DIR *dirp, const char *want)
{
    const struct dirent *entry;
    size_t length = strlen("/");
    int count = 0;

    errno = 0;
    entry = readdir(dirp);
    while ((entry != NULL) && (count < MANY)) {
        char wanted[NAME_MAX + 3] = "/";

        (void) strcat(wanted, entry->d_name);
        (void) strcat(wanted, "/");
        if (strstr(want, wanted) != NULL) {
            length += strlen(entry->d_name) + 1U;
        }
        count++;
        entry = readdir(dirp);
    }
    check("  no error at the end", errno, 0);
    // All names of want were there, and no other ones.
    check(name, (int64_t) length, (int64_t) strlen(want));
}

static void test_names_of(void)
{
    DIR *dirp = opendir("/work/d");
    const struct dirent *entry;
    struct stat status;
    int fildes;

    check_true("SRQ_LIBC_FILE_026: opendir()", dirp != NULL);
    check_names("SRQ_LIBC_FILE_027: readdir()", dirp, "/e/f/g/");
    check_names("  there is nothing more", dirp, "/");
    rewinddir(dirp);
    check_names("SRQ_LIBC_FILE_028: rewinddir()", dirp, "/e/f/g/");
    create("/work/d/h", "");
    (void) unlink("/work/d/f");
    rewinddir(dirp);
    check_names("  what has changed", dirp, "/e/g/h/");
    rewinddir(dirp);
    entry = readdir(dirp);
    check_true("SRQ_LIBC_FILE_027: the first name", entry != NULL);
    (void) chdir("/work/d");
    (void) stat(entry->d_name, &status);
    (void) chdir("/");
    check("  the number of the file", (int64_t) entry->d_ino,
          (int64_t) status.st_ino);
    check("SRQ_LIBC_FILE_029: closedir()", error_of(closedir(dirp)), 0);
    check("  once more", error_of(closedir(dirp)), EBADF);
    errno = 0;
    check_true("SRQ_LIBC_FILE_027: readdir() then", readdir(dirp) == NULL);
    check("  its error", errno, EBADF);
    rewinddir(dirp);

    // A file gets the descriptor that the directory had.
    fildes = open("/work/d/g", O_RDONLY);
    errno = 0;
    check_true("  with another file there", readdir(dirp) == NULL);
    check("  its error", errno, EBADF);
    check("SRQ_LIBC_FILE_029: closedir()", error_of(closedir(dirp)), EBADF);
    check("  the file is still open", error_of(close(fildes)), 0);
}

static void test_readdir_r(void)
{
    DIR *dirp = opendir("/work/d/");
    struct dirent entry;
    struct dirent *result = NULL;
    int64_t count = 0;
    int last = 0;

    check("SRQ_LIBC_FILE_027: readdir_r()", readdir_r(dirp, &entry, &result),
          0);
    while (result == &entry) {
        count++;
        last = readdir_r(dirp, &entry, &result);
    }
    check("  the number of names", count, 3);
    check_true("  the end", result == NULL);
    check("  it is no error", last, 0);
    (void) closedir(dirp);
    result = &entry;
    check("  a directory that is closed", readdir_r(dirp, &entry, &result),
          EBADF);
    check_true("  there is no name", result == NULL);
}

static void test_root_directory(void)
{
    DIR *dirp = opendir("/");
    DIR *other = opendir("/report");
    const struct dirent *entry;
    struct stat status;

    check_true("SRQ_LIBC_FILE_026: the root directory", dirp != NULL);
    check_names("SRQ_LIBC_FILE_027: the volumes", dirp,
                "/report/small/work/");
    rewinddir(dirp);
    entry = readdir(dirp);
    (void) stat(entry->d_name, &status);
    check("  the number of the first one", (int64_t) entry->d_ino,
          (int64_t) status.st_ino);
    check_true("SRQ_LIBC_FILE_026: a volume that can only be read",
               other != NULL);
    check("SRQ_LIBC_FILE_029: closedir()", error_of(closedir(dirp)), 0);
    check("  the other one", error_of(closedir(other)), 0);
}

static void test_no_directory(void)
{
    DIR *directories[OPEN_MAX];
    int64_t count = 0;

    check_true("SRQ_LIBC_FILE_026: a file", opendir("/work/d/g") == NULL);
    check("  its error", errno, ENOTDIR);
    check_true("  nothing", opendir("/work/d/i") == NULL);
    check("  its error", errno, ENOENT);
    (void) mkdir("/work/closed", S_IWUSR | S_IXUSR);
    check_true("  a directory that can't be read",
               opendir("/work/closed") == NULL);
    check("  its error", errno, EACCES);
    (void) rmdir("/work/closed");

    for (int i = 0; i < OPEN_MAX; i++) {
        directories[i] = opendir("/work/d");
        if (directories[i] != NULL) {
            count++;
        }
    }
    check("  as many as there are descriptors", count, OPEN_MAX - 3);
    check("  the error of the next one", errno, EMFILE);
    for (int i = 0; i < OPEN_MAX; i++) {
        if (directories[i] != NULL) {
            count -= 1 + error_of(closedir(directories[i]));
        }
    }
    check("SRQ_LIBC_FILE_029: all are closed", count, 0);
}

void test_directories(void)
{
    (void) mkdir("/work/d", S_IRWXU);
    (void) mkdir("/work/d/e", S_IRWXU);
    create("/work/d/f", "");
    create("/work/d/g", "");
    test_names_of();
    test_readdir_r();
    test_root_directory();
    test_no_directory();
    check("  all files are removed", error_of(unlink("/work/d/g")) +
                                         error_of(unlink("/work/d/h")) +
                                         error_of(rmdir("/work/d/e")) +
                                         error_of(rmdir("/work/d")), 0);
}
