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
	Descriptors of other things than files: the console, sockets and message
	queues. select(), posix_devctl() and mmap() with files.

	MISRA C:2025 Rule 11.3 deviation (this file): the standard wants the
	address of a socket as a pointer to a struct sockaddr.

	MISRA C:2025 Rule 11.6 deviation (this file): MAP_FAILED is an address
	that the standard gives as a number.
*/

#include <devctl.h>
#include <mqueue.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

#define PORT 5000U
#define MESSAGE "message"
#define MESSAGE_SIZE 8U

static void test_console(void)
{
    static const char text[] = "a line that write() writes\n";
    struct stat status;
    char byte;

    check("SRQ_LIBC_FILE_012: the standard output",
          write(STDOUT_FILENO, text, strlen(text)), (int64_t) strlen(text));
    check("  the standard error output",
          write(STDERR_FILENO, text, strlen(text)), (int64_t) strlen(text));
    check("  the standard input", error_of(write(STDIN_FILENO, text, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_011: the standard input is at its end",
          read(STDIN_FILENO, &byte, 1U), 0);
    check("  the standard output", error_of(read(STDOUT_FILENO, &byte, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_013: lseek()",
          error_of(lseek(STDOUT_FILENO, 0, SEEK_CUR)), ESPIPE);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(STDOUT_FILENO)),
          EINVAL);
    check("SRQ_LIBC_FILE_002: ftruncate()",
          error_of(ftruncate(STDOUT_FILENO, 0)), EINVAL);
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(STDIN_FILENO, &status)),
          0);
    check_true("  its type", S_ISCHR(status.st_mode));

    check("SRQ_LIBC_FILE_010: close() of the standard input",
          error_of(close(STDIN_FILENO)), 0);
    check("SRQ_LIBC_FILE_005: its descriptor is free",
          open("/work/f", O_RDONLY), STDIN_FILENO);
    check("SRQ_LIBC_FILE_011: it is that of a file now",
          read(STDIN_FILENO, &byte, 1U), 1);
    check("SRQ_LIBC_FILE_010: it is closed", error_of(close(STDIN_FILENO)), 0);
}

static void test_socket(void)
{
    const struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(0x0a000001U)
    };
    const int sock = socket(AF_INET, SOCK_DGRAM, 0);
    const int other = socket(AF_INET, SOCK_DGRAM, 0);
    struct stat status;
    struct stat second;
    char message[MESSAGE_SIZE * 2U] = "";

    // The own address: what it sends, it gets itself.
    (void) bind(sock, (const struct sockaddr *) &address, sizeof(address));
    (void) connect(sock, (const struct sockaddr *) &address, sizeof(address));
    check("SRQ_LIBC_FILE_012: a message",
          write(sock, MESSAGE, MESSAGE_SIZE), MESSAGE_SIZE);
    check("SRQ_LIBC_FILE_011: it is read", read(sock, message, sizeof(message)),
          MESSAGE_SIZE);
    check_text("  its text", message, MESSAGE);
    check("SRQ_LIBC_FILE_013: lseek()", error_of(lseek(sock, 0, SEEK_SET)),
          ESPIPE);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(sock)), EINVAL);
    check("SRQ_LIBC_FILE_002: ftruncate()", error_of(ftruncate(sock, 0)),
          EINVAL);
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(sock, &status)), 0);
    check_true("  its type", S_ISSOCK(status.st_mode));
    (void) fstat(other, &second);
    check_true("  another socket has another number",
               status.st_ino != second.st_ino);
    (void) close(other);
    check("SRQ_LIBC_FILE_010: close()", error_of(close(sock)), 0);
    check("  it is closed", error_of(write(sock, MESSAGE, MESSAGE_SIZE)),
          EBADF);
}

static void test_queue(void)
{
    struct mq_attr attributes = { .mq_maxmsg = 1, .mq_msgsize = 8 };
    struct stat status;
    char byte = 'x';
    mqd_t queue;

    (void) umask(S_IRUSR);
    queue = mq_open("/queue", O_RDWR | O_CREAT, S_IRUSR | S_IWUSR,
                    &attributes);
    (void) umask(0U);
    check("SRQ_LIBC_FILE_025: a message queue that can only be written",
          error_of(mq_open("/queue", O_RDONLY)), EACCES);
    check("SRQ_LIBC_FILE_010: its descriptor is none of a file",
          error_of(close(queue)), EBADF);
    check("SRQ_LIBC_FILE_011: read()", error_of(read(queue, &byte, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_012: write()", error_of(write(queue, &byte, 1U)),
          EBADF);
    check("SRQ_LIBC_FILE_013: lseek()", error_of(lseek(queue, 0, SEEK_SET)),
          EBADF);
    check("SRQ_LIBC_FILE_014: fsync()", error_of(fsync(queue)), EBADF);
    check("SRQ_LIBC_FILE_002: ftruncate()", error_of(ftruncate(queue, 0)),
          EBADF);
    check("SRQ_LIBC_FILE_015: fstat()", error_of(fstat(queue, &status)),
          EBADF);
    (void) mq_close(queue);
}

static void test_select(void)
{
    const int file = open("/work/f", O_RDWR);
    const int root = open("/", O_RDONLY);
    fd_set reading;
    fd_set writing;
    fd_set errors;
    int value = 1;

    FD_ZERO(&reading);
    FD_ZERO(&writing);
    FD_ZERO(&errors);
    FD_SET(file, &reading);
    FD_SET(file, &writing);
    FD_SET(file, &errors);
    FD_SET(STDOUT_FILENO, &errors);
    check("SRQ_LIBC_SELECT_015: a file is always ready",
          select(FD_SETSIZE, &reading, &writing, &errors, NULL), 3);
    check_true("  for reading", FD_ISSET(file, &reading) != 0);
    check_true("  for writing", FD_ISSET(file, &writing) != 0);
    check_true("  with an error", FD_ISSET(file, &errors) != 0);
    check_true("  the console without one",
               FD_ISSET(STDOUT_FILENO, &errors) == 0);
    FD_ZERO(&errors);
    FD_SET(root, &errors);
    check("  the root directory", select(FD_SETSIZE, NULL, NULL, &errors, NULL),
          1);
    check("SRQ_LIBC_NET_019: posix_devctl()",
          posix_devctl(file, FIONBIO, &value, sizeof(value), NULL), ENOTTY);
    check_true("SRQ_LIBC_FILE_003: mmap()",
               mmap(NULL, 1U, PROT_READ, MAP_SHARED, file, 0) == MAP_FAILED);
    check("  its error", errno, ENODEV);
    (void) close(file);
    (void) close(root);
}

void test_others(void)
{
    create("/work/f", "file");
    test_socket();
    test_queue();
    test_select();
    test_console();
    check("  the file is removed", error_of(unlink("/work/f")), 0);
}
