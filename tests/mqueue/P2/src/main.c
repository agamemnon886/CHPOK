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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: mq_close() and mq_unlink().
 */

/*
	The partition P2 of the test of the message queues of POSIX: its
	config.xml has none, so it can't create one. P1 has a message queue with
	the same name.
*/

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stddef.h>
#include <stdio.h>

#define MODE (S_IRUSR | S_IWUSR)
#define NAME "/commands"

static int fails;

static void check(const char *name, int got, int want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %d, want %d)\n", name, got, want);
        fails++;
    }
}

int main(void)
{
    struct mq_attr attr;

    errno = 0;
    check("SRQ_LIBC_MQ_003: no message queues, O_CREAT",
          mq_open(NAME, O_RDWR | O_CREAT, MODE, (struct mq_attr *) NULL), -1);
    check("  errno", errno, EACCES);
    errno = 0;
    check("SRQ_LIBC_MQ_004: that of P1 doesn't exist here",
          mq_open(NAME, O_RDWR), -1);
    check("  errno", errno, ENOENT);
    errno = 0;
    check("SRQ_LIBC_MQ_008: mq_getattr()", mq_getattr(0, &attr), -1);
    check("  errno", errno, EBADF);
    errno = 0;
    check("SRQ_LIBC_MQ_026: mq_close()", mq_close(0), -1);
    check("  errno", errno, EBADF);
    errno = 0;
    check("SRQ_LIBC_MQ_029: mq_unlink()", mq_unlink(NAME), -1);
    check("  errno", errno, ENOENT);
    (void) printf("P2 DONE: %d failure(s)\n", fails);
    return 0;
}
