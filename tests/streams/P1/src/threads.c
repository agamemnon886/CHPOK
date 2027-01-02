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
	Test of the streams, partition P1: several threads that use streams.

	MISRA C:2025 Rule 11.5 deviation (this file): the standard gives a
	thread its argument as a pointer to void.
*/

#include <pthread.h>
#include <semaphore.h>
#include "../../checks.h"
#include "tests.h"

// How many threads there are, and how many lines each of them writes.
#define THREADS 2
#define LINES 40
// The size of the buffer of the stream: less than a line.
#define SMALL 16U
// How many letters a line has in front of its number.
#define LETTERS 20
// The size of the stack of a thread.
#define STACK_BYTES 16384U

static FILE *shared;
// The letter of each thread: of its lines, or the name of its file.
static const char letters[THREADS] = { 'a', 'b' };
// Each thread posts it at its end.
static sem_t finished;

// Writes lines with the letter of this thread.
static void *write_lines(void *argument)
{
    const int *number = argument;
    char text[LETTERS + 1];

    (void) memset(text, (int) letters[*number], LETTERS);
    text[LETTERS] = '\0';
    for (int i = 0; i < LINES; i++) {
        (void) fprintf(shared, "%s%02d\n", text, i);
        (void) sched_yield();
    }
    (void) sem_post(&finished);

    return NULL;
}

// Opens, writes and closes a file of this thread, again and again.
static void *use_file(void *argument)
{
    const int *number = argument;
    const char name[] = { '/', 'w', 'o', 'r', 'k', '/', letters[*number],
                          '\0' };
    int count = 0;

    for (int i = 0; i < LINES; i++) {
        FILE *const stream = fopen(name, "a+");
        int first;

        (void) fputc(i, stream);
        (void) sched_yield();
        (void) fseek(stream, i, SEEK_SET);
        first = fgetc(stream);
        if ((fclose(stream) == 0) && (first == i)) {
            count++;
        }
    }
    if (count != LINES) {
        fails++;
    }
    (void) unlink(name);
    (void) sem_post(&finished);

    return NULL;
}

// Lets two threads run at the same time: both write lines, or both use files.
static void run_both(bool is_writing)
{
    static int numbers[THREADS] = { 0, 1 };
    pthread_attr_t attr;
    pthread_t thread;
    int error;

    (void) sem_init(&finished, 0, 0U);
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setstacksize(&attr, STACK_BYTES);
    for (int i = 0; i < THREADS; i++) {
        if (is_writing) {
            error = pthread_create(&thread, &attr, &write_lines, &numbers[i]);
        } else {
            error = pthread_create(&thread, &attr, &use_file, &numbers[i]);
        }
        check("  a thread is created", error, 0);
    }
    for (int i = 0; i < THREADS; i++) {
        (void) sem_wait(&finished);
    }
}

// Whether a line is one that write_lines() has written for a letter.
static bool is_line(const char *line, char letter, int number)
{
    char wanted[LETTERS + 4];

    (void) memset(wanted, (int) letter, LETTERS);
    (void) snprintf(&wanted[LETTERS], sizeof(wanted) - (size_t) LETTERS,
                    "%02d\n", number);

    return strcmp(line, wanted) == 0;
}

void test_threads(void)
{
    static char buffer[SMALL];
    const int32_t before = fails;
    int next[THREADS] = { 0, 0 };
    char line[LETTERS + 8];

    shared = fopen("/work/shared", "w+");
    (void) setvbuf(shared, buffer, _IOFBF, sizeof(buffer));
    run_both(true);
    (void) fseek(shared, 0, SEEK_SET);
    while (fgets(line, (int) sizeof(line), shared) != NULL) {
        for (int i = 0; i < THREADS; i++) {
            if (is_line(line, letters[i], next[i])) {
                next[i]++;
            }
        }
    }
    check("SRQ_LIBC_STDIO_026: the lines of one thread", next[0], LINES);
    check("  and of the other one", next[1], LINES);
    check("  closed", fclose(shared), 0);
    (void) unlink("/work/shared");

    run_both(false);
    check("SRQ_LIBC_STDIO_032: each thread has its own stream",
          fails - before, 0);
}
