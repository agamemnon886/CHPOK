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
	Test of the streams of libc, in a POSIX partition that changes its
	standard streams: so the results go to the standard error output.

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this file): the result
	of ftell() is checked, which also tells whether it has failed.
*/

#include "../../checks.h"

// The size of a line that a check reads.
#define LINE 32

FILE *const report = stderr;
int32_t fails;

// A string that is longer than the buffer of a stream.
static const char *long_text(void)
{
    static char text[BUFSIZ + 2U];

    (void) memset(text, (int) 'x', sizeof(text) - 1U);

    return text;
}

// The standard streams as the partition gets them.
static void test_start(void)
{
    char line[LINE] = "none";

    check("SRQ_LIBC_STDIO_042: stdin", fileno(stdin), STDIN_FILENO);
    check("  stdout", fileno(stdout), STDOUT_FILENO);
    check("  stderr", fileno(stderr), STDERR_FILENO);
    check("SRQ_LIBC_STDIO_024: the console gives no input", fgetc(stdin), EOF);
    check("SRQ_LIBC_STDIO_021: feof()", feof(stdin), 1);
    clearerr(stdin);
    check_true("SRQ_LIBC_STDIO_037: fgets()",
               fgets(line, (int) sizeof(line), stdin) == NULL);
    check("SRQ_LIBC_STDIO_038: fread()",
          (int64_t) fread(line, 1U, sizeof(line), stdin), 0);
    check("  that is no error", ferror(stdin), 0);
    errno = 0;
    check("SRQ_LIBC_STDIO_036: stdout is only for output", fgetc(stdout), EOF);
    check_error("  EBADF", EBADF);
    clearerr(stdout);
    check("SRQ_LIBC_STDIO_039: the console has no places",
          fseek(stdout, 0, SEEK_SET), -1);
    check_error("  ESPIPE", ESPIPE);
    check("SRQ_LIBC_STDIO_040: ftell()", ftell(stdout), -1);
    check_error("  ESPIPE", ESPIPE);
    check("SRQ_LIBC_STDIO_016: fflush()", fflush(stdin), 0);
    clearerr(stdin);
}

// The descriptor 0 becomes that of a file.
static void test_input(void)
{
    create("/report/input", "typed\nmore");
    check("SRQ_LIBC_FILE_010: the descriptor 0 is closed", close(STDIN_FILENO),
          0);
    errno = 0;
    check("SRQ_LIBC_STDIO_042: stdin has none", fgetc(stdin), EOF);
    check_error("  EBADF", EBADF);
    check("SRQ_LIBC_STDIO_035: fileno()", fileno(stdin), -1);
    check_error("  EBADF", EBADF);
    clearerr(stdin);
    check("  a file gets it", open("/report/input", O_RDONLY), STDIN_FILENO);
    check("SRQ_LIBC_STDIO_042: stdin reads the file", fgetc(stdin), (int) 't');
    check("  it is unbuffered", lseek(STDIN_FILENO, 0, SEEK_CUR), 1);
    check_true("SRQ_LIBC_STDIO_033: freopen()",
               freopen("/report/input", "r", stdin) == stdin);
    check("  it has the same descriptor", fileno(stdin), STDIN_FILENO);
    check("  it reads from the start", fgetc(stdin), (int) 't');
    check("SRQ_LIBC_STDIO_041: it is buffered",
          lseek(STDIN_FILENO, 0, SEEK_CUR), 10);
}

// The descriptor 1 becomes that of a file.
static void test_output(void)
{
    const char *const path = "/report/output";

    check("SRQ_LIBC_FILE_010: the descriptor 1 is closed",
          close(STDOUT_FILENO), 0);
    errno = 0;
    check("SRQ_LIBC_STDIO_042: stdout has none", printf("lost\n"), -1);
    check_error("  EBADF", EBADF);
    check("SRQ_LIBC_STDIO_013: puts()", puts("lost"), EOF);
    check_error("  EBADF", EBADF);
    check("  more than the buffer has room for", puts(long_text()), EOF);
    check_error("  EBADF", EBADF);
    check("  the error indicator", ferror(stdout), 1);
    clearerr(stdout);
    check("  a file gets it", open(path, O_WRONLY | O_CREAT, S_IRWXU),
          STDOUT_FILENO);
    check("SRQ_LIBC_STDIO_003: printf()", printf("number %d\n", 1), 9);
    check_file("  it writes to the file", path, "number 1\n");

    check_true("SRQ_LIBC_STDIO_033: freopen()",
               freopen(path, "a", stdout) == stdout);
    check("  it has the same descriptor", fileno(stdout), STDOUT_FILENO);
    check("SRQ_LIBC_STDIO_012: putchar()", putchar('2'), (int) '2');
    check("SRQ_LIBC_STDIO_013: puts()", puts(""), 0);
    check("SRQ_LIBC_STDIO_041: it is buffered", size_of(path), 9);
    check("SRQ_LIBC_STDIO_016: all streams", fflush(NULL), 0);
    check_file("  the file", path, "number 1\n2\n");

    check("SRQ_LIBC_FILE_010: its descriptor is closed", close(STDOUT_FILENO),
          0);
    check("SRQ_LIBC_STDIO_013: the buffer takes the text", puts("lost"), 0);
    errno = 0;
    check("SRQ_LIBC_STDIO_016: but no file", fflush(NULL), EOF);
    check_error("  EBADF", EBADF);
    clearerr(stdout);
}

/*
	The standard error output becomes a file, and then it has none. Nothing
	can be printed any more: tells whether all was right.
*/
static bool test_error(void)
{
    const char *const path = "/report/errors";
    char text[TEXT_SIZE] = "";
    bool is_open;
    bool is_lost;
    int fildes;

    is_open = freopen(path, "w", stderr) == stderr;
    errno = ENOENT;
    perror("P2");
    errno = ENOENT;
    perror("");
    (void) fflush(stderr);
    fildes = open(path, O_RDONLY);
    (void) read(fildes, text, sizeof(text) - 1U);
    (void) close(fildes);

    // It has the descriptor 1 now, the lowest one that was free.
    (void) close(fileno(stderr));
    errno = 0;
    perror(long_text());
    is_lost = (errno == EBADF) && (ferror(stderr) != 0);

    return is_open && is_lost &&
           (strcmp(text, "P2: File or directory not found\n"
                         "File or directory not found\n") == 0);
}

int main(void)
{
    const char *words = "the last words of P2\n";
    FILE *stream;

    test_start();
    test_input();
    test_output();
    (void) fprintf(stderr, "P2 DONE: %d failure(s)\n", (int) fails);
    if (!test_error()) {
        words = "perror() has failed\n";
    }
    // P1 checks this file. main() returns with the bytes in the buffer.
    stream = fopen("/report/last", "w");
    (void) fputs(words, stream);
    return 0;
}
