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
	mkdir(), rmdir(), unlink(), remove(), link(), rename() and access().

	The working directory is /work.
*/

#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

#define NO_AMODE 8

// How many names a file has.
static int64_t names_of(const char *path)
{
    struct stat status = { .st_nlink = 0U };

    (void) stat(path, &status);
    return status.st_nlink;
}

static void test_mkdir(void)
{
    check("SRQ_LIBC_FILE_017: mkdir()", error_of(mkdir("d", S_IRWXU)), 0);
    check("  with a slash", error_of(mkdir("d/e/", S_IRWXU)), 0);
    check("  once more", error_of(mkdir("d", S_IRWXU)), EEXIST);
    check("  a name with dots", error_of(mkdir("d/.", S_IRWXU)), EEXIST);
    check("  that of a file", error_of(mkdir("f", S_IRWXU)), EEXIST);
    check("  in a file", error_of(mkdir("f/d", S_IRWXU)), ENOTDIR);
    check("  in nothing", error_of(mkdir("nothing/d", S_IRWXU)), ENOENT);
    check("  the root directory", error_of(mkdir("/", S_IRWXU)), EEXIST);
    check("  in the root directory", error_of(mkdir("/d", S_IRWXU)), EROFS);
    check("  on a volume that isn't there",
          error_of(mkdir("/nothing/d", S_IRWXU)), ENOENT);
    check("  on a volume that can only be read",
          error_of(mkdir("/report/d", S_IRWXU)), EROFS);
    check("  in a directory that isn't there",
          error_of(mkdir("/report/nothing/d", S_IRWXU)), ENOENT);
    check("  in one that can't be changed",
          error_of(mkdir("fixed", S_IRUSR | S_IXUSR)) +
              error_of(mkdir("fixed/d", S_IRWXU)), EACCES);
}

static void test_access(void)
{
    check("SRQ_LIBC_FILE_016: a file that can be read and written",
          error_of(access("f", R_OK | W_OK)), 0);
    check("  but not executed", error_of(access("f", X_OK)), EACCES);
    check("  nor read and executed", error_of(access("f", R_OK | X_OK)),
          EACCES);
    check("  one that is there", error_of(access("f", F_OK)), 0);
    check("  a directory that can only be read",
          error_of(access("fixed", R_OK | X_OK)), 0);
    check("  not changed", error_of(access("fixed", W_OK)), EACCES);
    check("  one that can only be changed",
          error_of(mkdir("strange", S_IWUSR)) +
              error_of(access("strange", W_OK)), 0);
    check("  not read", error_of(access("strange", R_OK)), EACCES);
    check("  it is removed", error_of(rmdir("strange")), 0);
    check("  nothing", error_of(access("nothing", F_OK)), ENOENT);
    check("  a wrong mode", error_of(access("f", NO_AMODE)), EINVAL);
    check("  the root directory", error_of(access("/", R_OK | X_OK)), 0);
    check("  it can't be changed", error_of(access("/", W_OK)), EACCES);
    check("  a volume that can be changed", error_of(access("/work", W_OK)),
          0);
    check("  one that can only be read", error_of(access("/report", R_OK)), 0);
    check("  not changed", error_of(access("/report", W_OK)), EROFS);
}

static void test_link(void)
{
    check("SRQ_LIBC_FILE_021: link()", error_of(link("f", "d/g")), 0);
    check("  the file has two names", names_of("f"), 2);
    check_contents("  with the same contents", "d/g", "contents");
    check("  a name that is there", error_of(link("f", "d/g")), EEXIST);
    check("  that of a directory", error_of(link("f", "d")), EEXIST);
    check("  with a slash", error_of(link("f", "d/")), EEXIST);
    check("  the root directory", error_of(link("f", "/")), EEXIST);
    check("  a new name with a slash", error_of(link("f", "new/")), ENOENT);
    check("  that of a file with a slash", error_of(link("f", "d/g/")),
          ENOTDIR);
    check("  in a directory that isn't there",
          error_of(link("f", "nothing/f")), ENOENT);
    check("  in the root directory", error_of(link("f", "/f")), EROFS);
    check("  on another volume", error_of(link("f", "/small/f")), EXDEV);
    check("  in a directory that isn't there",
          error_of(link("f", "/small/nothing/f")), ENOENT);
    check("  a file that isn't there", error_of(link("nothing", "new")),
          ENOENT);
    check("  for another volume", error_of(link("nothing", "/small/f")),
          ENOENT);
    check("  on a volume that can only be read",
          error_of(link("/report/nothing", "/report/new")), ENOENT);
    check("  a directory", error_of(link("d", "new")), EPERM);
    check("  with a slash", error_of(link("d/", "new")), EPERM);
    check("  a file with a slash", error_of(link("f/", "new")), ENOTDIR);
    check("  the root directory", error_of(link("/", "new")), EPERM);
    check("  a name in the root directory", error_of(link("/f", "new")),
          ENOENT);
}

static void test_unlink(void)
{
    check("SRQ_LIBC_FILE_019: unlink()", error_of(unlink("d/g")), 0);
    check("  the file has one name", names_of("f"), 1);
    check("  once more", error_of(unlink("d/g")), ENOENT);
    check("  a directory", error_of(unlink("d")), EPERM);
    check("  with a slash", error_of(unlink("d/")), EPERM);
    check("  with a dot", error_of(unlink("d/.")), EPERM);
    check("  a file with a slash", error_of(unlink("f/")), ENOTDIR);
    check("  the root directory", error_of(unlink("/")), EPERM);
    check("  a name in the root directory", error_of(unlink("/f")), ENOENT);
    check("  on a volume that can only be read",
          error_of(unlink("/report/nothing")), ENOENT);
}

static void test_rmdir(void)
{
    check("SRQ_LIBC_FILE_018: a directory that isn't empty",
          error_of(rmdir("d")), ENOTEMPTY);
    check("  rmdir()", error_of(rmdir("d/e/")), 0);
    check("  once more", error_of(rmdir("d/e")), ENOENT);
    check("  with a dot", error_of(rmdir("d/.")), EINVAL);
    check("  with a dot and slashes", error_of(rmdir("d/.//")), EINVAL);
    check("  a file", error_of(rmdir("f")), ENOTDIR);
    check("  the root directory", error_of(rmdir("/")), EBUSY);
    check("  a volume", error_of(rmdir("/small")), EBUSY);
    check("  a name in the root directory", error_of(rmdir("/d")), ENOENT);
    check("  on a volume that can only be read",
          error_of(rmdir("/report/nothing")), ENOENT);
}

static void test_remove(void)
{
    (void) mkdir("e", S_IRWXU);
    create("g", "g");
    check("SRQ_LIBC_FILE_020: a file", error_of(remove("g")), 0);
    check("  once more", error_of(remove("g")), ENOENT);
    check("  a directory", error_of(remove("e")), 0);
    check("  once more", error_of(remove("e")), ENOENT);
    check("  the working directory", error_of(remove("/work")), EBUSY);
}

static void test_rename(void)
{
    (void) mkdir("e", S_IRWXU);
    create("g", "g");
    check("SRQ_LIBC_FILE_022: rename()", error_of(rename("f", "h")), 0);
    check("  the old name", error_of(access("f", F_OK)), ENOENT);
    check_contents("  the new name", "h", "contents");
    check("  one that is there", error_of(rename("h", "g")), 0);
    check_contents("  its file is replaced", "g", "contents");
    check("  the same name", error_of(rename("g", "g")), 0);
    check("  two names of one file",
          error_of(link("g", "h")) + error_of(rename("g", "h")), 0);
    check("  both are still there", names_of("g"), 2);
    check("  a directory", error_of(rename("e", "d/e")), 0);
    check("  with slashes", error_of(rename("d/e/", "e")), 0);
    check("  an empty one is replaced",
          error_of(mkdir("d/e", S_IRWXU)) + error_of(rename("e", "d/e/")), 0);
    check("  one that isn't empty",
          error_of(mkdir("e", S_IRWXU)) + error_of(rename("e", "d")),
          ENOTEMPTY);
    check("  a file to a directory", error_of(rename("g", "e")), EISDIR);
    check("  a directory to a file", error_of(rename("e", "g")), ENOTDIR);
    check("  into itself", error_of(rename("d", "d/e/d")), EINVAL);
    check("  a file with a slash", error_of(rename("g/", "new")), ENOTDIR);
    check("  to a name with a slash", error_of(rename("g", "new/")), ENOTDIR);
    check("  to that of a file with a slash", error_of(rename("g", "h/")),
          ENOTDIR);
    check("  nothing to a name with a slash",
          error_of(rename("nothing", "new/")), ENOENT);
    check("  with a dot", error_of(rename("e/.", "new")), EINVAL);
    check("  with a dot and a slash", error_of(rename("e/./", "new")), EINVAL);
    check("  to a name with a dot", error_of(rename("e", "d/.")), EINVAL);
    check("  with two dots", error_of(rename("d/e/..", "new")), EINVAL);
    check("  a file that isn't there", error_of(rename("nothing", "new")),
          ENOENT);
    check("  into a directory that isn't there",
          error_of(rename("g", "nothing/g")), ENOENT);
    check("  by a way that isn't there",
          error_of(rename("g", "nothing/../h")), ENOENT);
    check("  to another volume", error_of(rename("g", "/small/g")), EXDEV);
    create("/small/g", "");
    check("  to a file of another volume", error_of(rename("g", "/small/g")),
          EXDEV);
    (void) unlink("/small/g");
    check("  in a directory that isn't there",
          error_of(rename("g", "/small/nothing/g")), ENOENT);
    check("  nothing to another volume",
          error_of(rename("nothing", "/small/g")), ENOENT);
    check("  into the root directory", error_of(rename("g", "/g")), EROFS);
    check("  the root directory", error_of(rename("/", "new")), EBUSY);
    check("  a name in the root directory", error_of(rename("/g", "new")),
          ENOENT);
    check("  a volume to itself", error_of(rename("/small", "/small")), 0);
    check("  to another volume", error_of(rename("/small", "/work")), EXDEV);
    check("  on a volume that can only be read",
          error_of(rename("/report", "/report")), 0);
    check("  a file that isn't there",
          error_of(rename("/report/nothing", "/report/new")), ENOENT);
}

void test_names(void)
{
    check("SRQ_LIBC_FILE_023: into a volume", error_of(chdir("/work")), 0);
    create("f", "contents");
    test_mkdir();
    test_access();
    test_link();
    test_unlink();
    test_rmdir();
    test_remove();
    test_rename();
    check("  all files are removed", error_of(unlink("g")) +
                                         error_of(unlink("h")) +
                                         error_of(rmdir("d/e")) +
                                         error_of(rmdir("d")) +
                                         error_of(rmdir("e")) +
                                         error_of(rmdir("fixed")), 0);
    (void) chdir("/");
}
