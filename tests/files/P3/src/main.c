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
	Test of the files on volumes, in a partition whose configuration has
	none.

	The last line is "P3 DONE: <n> failure(s)" (see tests/README).
*/

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <core/syscall.h>

static int fails;

static void check(const char *name, int32_t got, int32_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %d, want %d)\n", name, (int) got,
                      (int) want);
        fails++;
    }
}

int main(void)
{
    const jet_file_path_t path = { .bytes = "", .length = 0U, .volume = 0U };
    jet_volume_status_t volume;
    jet_file_status_t status;
    RETURN_CODE_TYPE ret;

    check("SRQ_JET_FILE_001: P3 has no volume",
          jet_volume_get_status(0U, &volume), ENOENT);
    check("  and no file",
          jet_file_open(&path, JET_FILE_READ, 0U, &status), ENOENT);
    check("  nor an open one", jet_file_close(0U), EBADF);
    (void) printf("P3 DONE: %d failure(s)\n", fails);
    SET_PARTITION_MODE(IDLE, &ret);
    return 0;
}
