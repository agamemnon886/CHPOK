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
	What P1 and P2 of the test of the streams have in common: how they
	check, and how they look at files without a stream.

	MISRA C:2025 Rule 8.7 deviation (this header): P2 uses its functions in
	one file only.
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
#include <sys/types.h>
#include <unistd.h>

// The longest text that check_file() reads.
#define TEXT_SIZE 128

// The stream that the results go to.
extern FILE *const report;

// How many checks of this partition have failed.
extern int32_t fails;

// Checks a number, and prints the result.
static inline void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) fprintf(report, "TEST %s: PASS\n", name);
    } else {
        (void) fprintf(report, "TEST %s: FAIL (got %lld, want %lld)\n", name,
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
        (void) fprintf(report, "TEST %s: PASS\n", name);
    } else {
        (void) fprintf(report, "TEST %s: FAIL (got \"%s\", want \"%s\")\n",
                       name, got, want);
        fails++;
    }
}

// Whether an array begins with these bytes.
static inline bool has_bytes(const char *got, const char *want, size_t size)
{
    bool is_same = true;

    for (size_t i = 0U; i < size; i++) {
        if (got[i] != want[i]) {
            is_same = false;
        }
    }

    return is_same;
}

// Checks the error number that a function has stored.
static inline void check_error(const char *name, int want)
{
    const int got = errno;

    check(name, got, want);
    errno = 0;
}

/*
	Checks the text of a file, read with a descriptor: what a stream still
	has in its buffer isn't there.
*/
static inline void check_file(const char *name, const char *path,
                              const char *want)
{
    char text[TEXT_SIZE] = "";
    const int fildes = open(path, O_RDONLY);

    (void) read(fildes, text, sizeof(text) - 1U);
    (void) close(fildes);
    check_text(name, text, want);
}

// The size of a file, or -1 if there is none.
static inline int64_t size_of(const char *path)
{
    const int fildes = open(path, O_RDONLY);
    const int64_t size = lseek(fildes, 0, SEEK_END);

    (void) close(fildes);

    return size;
}

// Creates a file with a text, or gives one this text, without a stream.
static inline void create(const char *path, const char *text)
{
    const int fildes = open(path, O_WRONLY | O_CREAT | O_TRUNC,
                            S_IRUSR | S_IWUSR);

    check("  a file is created", write(fildes, text, strlen(text)),
          (int64_t) strlen(text));
    (void) close(fildes);
}

#endif /* CHECKS_H */
