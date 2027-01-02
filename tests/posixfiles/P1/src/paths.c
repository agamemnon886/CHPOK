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

// Paths and the working directory: chdir() and getcwd().

#include <limits.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

// A name with as many bytes as one can have, and one with one more.
#define LONGEST_NAME \
    "longest-name-------------------------------------------------63"
#define TOO_LONG_NAME LONGEST_NAME "+"
// How many directories with such names are in each other.
#define DEEP 15

static char path[PATH_MAX + 1];

static void check_directory(const char *name, const char *want)
{
    (void) memset(path, 0, sizeof(path));
    (void) getcwd(path, sizeof(path));
    check_text(name, path, want);
}

static void test_getcwd(void)
{
    check_directory("SRQ_LIBC_FILE_023: the first working directory", "/");
    check_true("SRQ_LIBC_FILE_024: getcwd() without an array",
               getcwd(NULL, sizeof(path)) == NULL);
    check("  its error", errno, EINVAL);
    check_true("  with an array of no bytes", getcwd(path, 0U) == NULL);
    check("  its error", errno, EINVAL);
    check_true("  with one that is too small", getcwd(path, 1U) == NULL);
    check("  its error", errno, ERANGE);
    check_true("  with one that is large enough", getcwd(path, 2U) == path);
}

// Relative paths and the dots in a path, from /work/a.
static void test_steps(void)
{
    static const char *const good[] = {
        "f", "./f", ".//f", "b/../f", "b/./../f", "../a/f", "b/../../a/f",
        "/work/a/f", "//work///a//f", "/work/a/./f", "/../work/a/f",
        "/./../work/../work/a/f", "../../../work/a/f"
    };
    static const char *const directories[] = {
        ".", "./", "..", "b", "b/", "b//", "b/.", "b/..", "/", "//", "/.",
        "/..", "/work", "/work/"
    };

    for (size_t i = 0U; i < (sizeof(good) / sizeof(good[0])); i++) {
        check_contents("SRQ_LIBC_FILE_030: a path that leads to f", good[i],
                       "the file");
    }
    for (size_t i = 0U; i < (sizeof(directories) / sizeof(directories[0]));
         i++) {
        check("  a path that leads to a directory",
              try_open(directories[i], O_RDONLY | O_DIRECTORY, 0U), 0);
    }
    check("  an empty path", error_of(access("", F_OK)), ENOENT);
    check("  a directory that isn't there",
          error_of(access("nothing/f", F_OK)), ENOENT);
    check("  two dots behind it", error_of(access("nothing/../f", F_OK)),
          ENOENT);
    check("  a file as a directory", error_of(access("f/f", F_OK)), ENOTDIR);
    check("  a dot behind it", error_of(access("f/.", F_OK)), ENOTDIR);
    check("  two dots behind it", error_of(access("f/../f", F_OK)), ENOTDIR);
    check("  a slash behind it", error_of(access("f/", F_OK)), ENOTDIR);
    check("  a volume that isn't there", error_of(access("/nothing", F_OK)),
          ENOENT);
    check("  a file in it", error_of(access("/nothing/f", F_OK)), ENOENT);
    check("  a volume with a longer name", error_of(access("/works", F_OK)),
          ENOENT);
    check("  one with a shorter name", error_of(access("/wor", F_OK)), ENOENT);
}

// A directory in which the partition may not search: the mode has no x.
static void test_closed(void)
{
    check("SRQ_LIBC_FILE_017: a directory that is closed",
          error_of(mkdir("closed", S_IRUSR | S_IWUSR)), 0);
    check("SRQ_LIBC_FILE_030: a path through it",
          error_of(access("closed/f", F_OK)), EACCES);
    check("  a dot in it", error_of(access("closed/.", F_OK)), EACCES);
    check("  two dots in it", error_of(access("closed/../f", F_OK)), EACCES);
    check("  only its name", error_of(access("closed/", F_OK)), 0);
    check("SRQ_LIBC_FILE_023: it as the working directory",
          error_of(chdir("closed")), EACCES);
    check("  it is removed", error_of(rmdir("closed")), 0);
}

static void test_chdir(void)
{
    check("SRQ_LIBC_FILE_023: chdir() into a directory",
          error_of(chdir("b")), 0);
    check_directory("  the working directory", "/work/a/b");
    check("SRQ_LIBC_FILE_018: the directory in which it is can't be removed",
          error_of(rmdir("/work/a")), EBUSY);
    check("SRQ_LIBC_FILE_022: nor can it get another name",
          error_of(rename("/work/a", "/work/c")), EBUSY);
    check_true("SRQ_LIBC_FILE_024: an array that is one byte too small",
               getcwd(path, strlen("/work/a/b")) == NULL);
    check("  its error", errno, ERANGE);
    check_true("  one that is just large enough",
               getcwd(path, strlen("/work/a/b") + 1U) == path);
    check("SRQ_LIBC_FILE_023: chdir() with dots and slashes",
          error_of(chdir("..//./b/../")), 0);
    check_directory("  the working directory", "/work/a");
    check("  into a file", error_of(chdir("f")), ENOTDIR);
    check("  into nothing", error_of(chdir("nothing")), ENOENT);
    check("  without a path", error_of(chdir("")), ENOENT);
    check_directory("  the working directory is the same", "/work/a");
    check("SRQ_LIBC_FILE_018: it can't be removed",
          error_of(rmdir("../a")), EBUSY);
    check("  nor a directory in which it is", error_of(rmdir("/work")), EBUSY);
    check("SRQ_LIBC_FILE_022: it can't get another name",
          error_of(rename("/work/a", "/work/c")), EBUSY);
    check("  nor can it be replaced", error_of(rename("b", "/work/a")), EBUSY);
    check("  one that begins with the same name can be removed",
          error_of(mkdir("/work/ab", S_IRWXU)), 0);
    check("  the other one as the working directory",
          error_of(chdir("/work/ab")), 0);
    check("  the first one isn't in use then, but it isn't empty",
          error_of(rmdir("/work/a")), ENOTEMPTY);
    check("  back again", error_of(chdir("../a")), 0);
    check("  the other one is removed", error_of(rmdir("/work/ab")), 0);
}

// Names and paths with as many bytes as there can be.
static void test_lengths(void)
{
    size_t length = strlen("/work/a");
    int64_t wrong = 0;

    create(LONGEST_NAME, "63 bytes");
    check("SRQ_LIBC_FILE_030: a name with 64 bytes",
          error_of(access(TOO_LONG_NAME, F_OK)), ENAMETOOLONG);
    check("  behind it", error_of(access(TOO_LONG_NAME "/f", F_OK)),
          ENAMETOOLONG);
    check("  in the root directory", error_of(access("/" TOO_LONG_NAME, F_OK)),
          ENAMETOOLONG);
    check_contents("  one with 63 bytes", LONGEST_NAME, "63 bytes");
    check("  it is removed", error_of(unlink(LONGEST_NAME)), 0);

    // "./././f" with 1023 bytes, and one more slash.
    for (size_t i = 0U; i < (size_t) PATH_MAX; i += 2U) {
        path[i] = '.';
        path[i + 1U] = '/';
    }
    path[PATH_MAX - 2] = 'f';
    path[PATH_MAX - 1] = '\0';
    check("  a path with 1023 bytes", error_of(access(path, F_OK)), 0);
    path[PATH_MAX - 2] = '/';
    path[PATH_MAX - 1] = 'f';
    path[PATH_MAX] = '\0';
    check("  one with 1024 bytes", error_of(access(path, F_OK)), ENAMETOOLONG);

    // Directories in each other, until the whole path is nearly as long.
    for (int i = 0; i < DEEP; i++) {
        wrong += error_of(mkdir(LONGEST_NAME, S_IRWXU));
        wrong += error_of(chdir(LONGEST_NAME));
        length += strlen("/" LONGEST_NAME);
    }
    check("SRQ_LIBC_FILE_023: into 15 directories with long names", wrong, 0);
    (void) getcwd(path, sizeof(path));
    check("  the length of the path", (int64_t) strlen(path),
          (int64_t) length);
    // A name that makes the path 1023 bytes long, and one that is longer.
    (void) memset(path, 'n', sizeof(path));
    path[((size_t) PATH_MAX - length) - 2U] = '\0';
    check("SRQ_LIBC_FILE_030: a path with 1023 bytes in all",
          error_of(access(path, F_OK)), ENOENT);
    path[((size_t) PATH_MAX - length) - 2U] = 'n';
    path[((size_t) PATH_MAX - length) - 1U] = '\0';
    check("  one with 1024 bytes in all", error_of(access(path, F_OK)),
          ENAMETOOLONG);
    for (int i = 0; i < DEEP; i++) {
        wrong += error_of(chdir(".."));
        wrong += error_of(rmdir(LONGEST_NAME));
    }
    check("  back again", wrong, 0);
    check_directory("  the working directory", "/work/a");
}

void test_paths(void)
{
    test_getcwd();
    check("SRQ_LIBC_FILE_017: mkdir()", error_of(mkdir("/work/a", S_IRWXU)), 0);
    check("  a relative path", error_of(mkdir("work/a/b", S_IRWXU)), 0);
    create("work/a/f", "the file");
    check("SRQ_LIBC_FILE_023: chdir()", error_of(chdir("/work/a")), 0);
    test_steps();
    test_closed();
    test_chdir();
    test_lengths();
    check("  back to the root directory", error_of(chdir("../..")), 0);
    check_directory("  the working directory", "/");
    check("  the directory is removed", error_of(rmdir("/work/a/b")), 0);
    check("  the file is removed", error_of(unlink("/work/a/f")), 0);
    check("  the other directory is removed", error_of(rmdir("/work/a")), 0);
}
