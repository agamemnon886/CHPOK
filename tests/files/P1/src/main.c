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
	Test of the files on volumes, in a POSIX partition that may write.

	It calls the kernel itself (jetos/kernel/fs), without libc. A check is
	named after the requirement that it verifies.

	P1 starts three times: twice, it starts again in the middle of a call of
	the kernel. The last line is "P1 DONE: <n> failure(s)" (see
	tests/README).
*/

#include <stdio.h>
#include "helpers.h"

int main(void)
{
    switch (count_starts()) {
    case 0U:
        (void) use_neighbour(true);
        test_open();
        test_contents();
        test_names();
        test_threads();
        test_partner();
        restart_in_write();
        break;
    case 1U:
        check_after_write();
        restart_in_open();
        break;
    default:
        check_after_open();
        check("SRQ_JET_FILE_032: nobody has written there",
              use_neighbour(false), 0);
        break;
    }
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
