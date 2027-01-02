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
	What P1 and P2 of the test of the functions for files have in common:
	how they check, and how they wait for each other.

	MISRA C:2025 Rule 8.7 deviation (this header): P2 uses its functions in
	one file only.

	MISRA C:2025 Rule 21.10 deviation (this header): the test sleeps with
	nanosleep() of <time.h>.
*/

#ifndef CHECKS_H
#define CHECKS_H

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// The longest text that check_contents() reads.
#define TEXT_SIZE 64
// How long a partition waits before it looks again for a file of the other one.
#define WAIT_NSECS 1000000

/*
	The files with which P1 and P2 wait for each other. P1 creates /work/go
	when it has files for P2, P2 creates /report/seen when it has looked at
	them, and P1 then creates /work/end.
*/
#define GO "go"
#define SEEN "seen"
#define END "end"

// How many checks of this partition have failed.
extern int32_t fails;

// Checks a number, and prints the result.
static inline void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

// Checks that a condition is true, and prints the result.
static inline void check_true(const char *name, bool condition)
{
    int64_t got = 0;

    if (condition) {
        got = 1;
    }
    check(name, got, 1);
}

// Checks a text, and prints the result.
static inline void check_text(const char *name, const char *got,
                              const char *want)
{
    if (strcmp(got, want) == 0) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got \"%s\", want \"%s\")\n", name, got,
                      want);
        fails++;
    }
}

// What a function has returned tells: 0, or the error number after -1.
static inline int32_t error_of(int64_t result)
{
    int32_t error = 0;

    if (result == -1) {
        error = errno;
    }

    return error;
}

// Opens a file, and tells what is wrong with it: 0 or the error number.
static inline int32_t try_open(const char *path, int flags, mode_t mode)
{
    const int fildes = open(path, flags, mode);
    const int32_t error = error_of(fildes);

    if (fildes >= 0) {
        (void) close(fildes);
    }

    return error;
}

// Creates a file with a text, or gives one this text.
static inline void create(const char *path, const char *text)
{
    const int fildes = open(path, O_WRONLY | O_CREAT | O_TRUNC,
                            S_IRUSR | S_IWUSR);

    check("  a file is created", error_of(fildes), 0);
    check("  a text is written", write(fildes, text, strlen(text)),
          (int64_t) strlen(text));
    check("  the file is closed", error_of(close(fildes)), 0);
}

// Checks that a file has a text.
static inline void check_contents(const char *name, const char *path,
                                  const char *text)
{
    char buffer[TEXT_SIZE] = "";
    const int fildes = open(path, O_RDONLY);

    (void) read(fildes, buffer, sizeof(buffer) - 1U);
    (void) close(fildes);
    check_text(name, buffer, text);
}

// Waits until a file is there.
static inline void await_file(const char *path)
{
    const struct timespec interval = { .tv_sec = 0, .tv_nsec = WAIT_NSECS };

    while (access(path, F_OK) != 0) {
        (void) nanosleep(&interval, NULL);
    }
}

#endif // CHECKS_H
