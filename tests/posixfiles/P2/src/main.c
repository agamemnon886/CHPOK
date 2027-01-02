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
	Test of the functions of libc for files and directories, in a POSIX
	partition that may only read the files of P1: the volume "work" of P1 is
	"from_one" here. It may write to the volume "report".

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).
*/

#include <dirent.h>
#include <sys/stat.h>
#include "../../checks.h"

int32_t fails;

static void test_reading(void)
{
    const int fildes = open("for_two", O_RDONLY);
    DIR *dirp = opendir(".");
    int64_t count = 0;

    check("SRQ_LIBC_FILE_008: a file of P1", error_of(fildes), 0);
    check("SRQ_LIBC_FILE_002: it can't be shortened",
          error_of(ftruncate(fildes, 0)), EBADF);
    check_contents("SRQ_LIBC_FILE_011: what P1 has written", "for_two",
                   "a file for P2");
    check("SRQ_LIBC_FILE_016: it can be read",
          error_of(access("for_two", R_OK)), 0);
    check("  not written", error_of(access("for_two", W_OK)), EROFS);
    check_true("SRQ_LIBC_FILE_026: opendir()", dirp != NULL);
    while (readdir(dirp) != NULL) {
        count++;
    }
    check("SRQ_LIBC_FILE_027: the files of P1", count, 2);
    check("SRQ_LIBC_FILE_029: closedir()", error_of(closedir(dirp)), 0);
    check("SRQ_LIBC_FILE_010: close()", error_of(close(fildes)), 0);
}

// What would change the volume.
static void test_changes(void)
{
    check("SRQ_LIBC_FILE_008: for writing", try_open("for_two", O_RDWR, 0U),
          EROFS);
    check("  with O_TRUNC", try_open("for_two", O_WRONLY | O_TRUNC, 0U),
          EROFS);
    check("  a file that exists, with O_CREAT",
          try_open("for_two", O_RDONLY | O_CREAT, S_IRWXU), 0);
    check("  a new file", try_open("new", O_RDONLY | O_CREAT, S_IRWXU), EROFS);
    check("  one that isn't there", try_open("nothing", O_RDWR, 0U), ENOENT);
    check("SRQ_LIBC_FILE_017: mkdir()", error_of(mkdir("new", S_IRWXU)),
          EROFS);
    check("SRQ_LIBC_FILE_019: unlink()", error_of(unlink("for_two")), EROFS);
    check("SRQ_LIBC_FILE_020: remove()", error_of(remove("for_two")), EROFS);
    check("SRQ_LIBC_FILE_021: link()", error_of(link("for_two", "new")),
          EROFS);
    check("  to another volume", error_of(link("for_two", "/report/new")),
          EXDEV);
    check("SRQ_LIBC_FILE_022: rename()", error_of(rename("for_two", "new")),
          EROFS);
    check("  to the same name", error_of(rename("for_two", "./for_two")), 0);
    check("  to another volume",
          error_of(rename("for_two", "/report/new")), EXDEV);
    check("SRQ_LIBC_FILE_030: the name that P1 has for it",
          error_of(access("/work", F_OK)), ENOENT);
}

int main(void)
{
    await_file("/from_one/" GO);
    check("SRQ_LIBC_FILE_023: chdir()", error_of(chdir("/from_one")), 0);
    test_reading();
    test_changes();
    create("/report/" SEEN, "a file for P2");
    await_file("/from_one/" END);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
