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
	Test of the streams of libc for files, in a POSIX partition that may
	write to two volumes, and read a third one.

	A check is named after the requirement that it verifies. The last line
	is "P1 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 21.10 deviation (this file): the test sleeps with
	nanosleep() of <time.h>.
*/

#include <time.h>
#include "../../checks.h"
#include "tests.h"

// How long P1 waits before it looks again for the last file of P2.
#define WAIT_NSECS 1000000
// The steps and the values of the bytes of fill().
#define FILL_FACTOR 7U
#define FILL_VALUES 251U

FILE *const report = stdout;
int32_t fails;

void fill(char *bytes, size_t size)
{
    for (size_t i = 0U; i < size; i++) {
        bytes[i] = (char) (uint8_t) ((i * FILL_FACTOR) % FILL_VALUES);
    }
}

bool is_filled(const char *bytes, size_t size, size_t from)
{
    bool is_right = true;

    for (size_t i = 0U; i < size; i++) {
        if (bytes[i] !=
            (char) (uint8_t) (((from + i) * FILL_FACTOR) % FILL_VALUES)) {
            is_right = false;
        }
    }

    return is_right;
}

// The main() of P2 returns without closing the stream of its last file.
static void test_partner(void)
{
    const struct timespec delay = { .tv_sec = 0, .tv_nsec = WAIT_NSECS };

    while (size_of("/report/last") < 1) {
        (void) nanosleep(&delay, NULL);
    }
    check_file("SRQ_LIBC_PTHREAD_004: what was in the buffer of P2",
               "/report/last", "the last words of P2\n");
}

int main(void)
{
    test_open();
    test_output();
    test_input();
    test_position();
    test_close();
    test_threads();
    test_partner();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
