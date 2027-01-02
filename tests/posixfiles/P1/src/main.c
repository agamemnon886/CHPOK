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
	partition that may write to two volumes, and read a third one.

	A check is named after the requirement that it verifies. The last line
	is "P1 DONE: <n> failure(s)" (see tests/README).
*/

#include "../../checks.h"
#include "tests.h"

int32_t fails;

// Waits until P2 has looked at the files.
static void test_partner(void)
{
    create("/work/for_two", "a file for P2");
    create("/work/" GO, "");
    await_file("/report/" SEEN);
    check("SRQ_LIBC_FILE_008: no file can be created for P2",
          try_open("/report/new", O_RDWR | O_CREAT, S_IRUSR), EROFS);
    check("  and none can be changed",
          try_open("/report/" SEEN, O_WRONLY, 0U), EROFS);
    check("  one that isn't there isn't there",
          try_open("/report/nothing", O_WRONLY, 0U), ENOENT);
    check("  nor is its directory",
          try_open("/report/nothing/new", O_RDWR | O_CREAT, S_IRUSR), ENOENT);
    check_contents("SRQ_LIBC_FILE_011: the text of P2", "/report/" SEEN,
                   "a file for P2");
    create("/work/" END, "");
}

int main(void)
{
    test_paths();
    test_open();
    test_contents();
    test_names();
    test_status();
    test_directories();
    test_others();
    test_threads();
    test_partner();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
