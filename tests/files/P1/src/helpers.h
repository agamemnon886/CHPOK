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
	What the files of P1 of the test of files share.
*/

#ifndef HELPERS_H
#define HELPERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <uapi/file_types.h>

// The volumes, in the order of config.xml: see there.
#define DATA 0U
#define SMALL 1U
#define OTHER 2U
#define DEEP 3U
// The number of no volume.
#define NO_VOLUME 4U

// The size of a block of a volume.
#define BLOCK 1024U
// How many bytes the largest file of the test has.
#define BIG (128U * BLOCK)

// Reading and writing, and a new file.
#define BOTH (JET_FILE_READ | JET_FILE_WRITE)
#define NEW (BOTH | JET_FILE_CREATE | JET_FILE_EXCLUSIVE)
// The permission bits of most files and directories: 600 and 700 as octal
// numbers.
#define FILE_MODE 0x180U
#define DIRECTORY_MODE 0x1c0U

// An address that the partition may not use.
#define BAD_ADDRESS ((void *) 0x10U)
// A number that no open file has.
#define NO_FILE 0xffffffffU

// The size of the file that main() and the worker use at the same time.
#define SIZE (40U * BLOCK)
// A name in a directory that takes some time to copy.
#define LONG_NAME "d/long-name-----------------------------------------------x"

// What the worker does: the calls of the kernel.
typedef enum {
    WORK_READ,
    WORK_WRITE,
    WORK_RESIZE,
    // These three with LONG_NAME, and a file with the name "file".
    WORK_OPEN,
    WORK_LINK,
    WORK_RENAME,
    WORK_FIND,
    // Reads a directory until it has no name "x" any more.
    WORK_LIST,
    // Writes the file again and again until the work is stopped, in turn with
    // main().
    WORK_WRITE_AGAIN,
    // Opens and closes a file with a long path, without an end.
    WORK_OPEN_AGAIN
} work_e;

// What the worker gets for it, and what the kernel has returned.
typedef struct {
    work_e what;
    uint32_t id;
    jet_file_part_t part;
    int32_t ret;
    volatile bool is_running;
    // For WORK_WRITE_AGAIN: whether it has to end, and how often the kernel has
    // refused to write because of main(), or gave a wrong result.
    volatile bool is_stopped;
    int32_t refused;
    int32_t wrong;
} work_t;

extern int32_t fails;

// What is written, and what is read.
extern uint8_t out[BIG];
extern uint8_t in[BIG];

// The worker: a thread with a lower priority than main(). What it reads and
// writes is in worker_bytes.
extern work_t work;
extern uint8_t worker_bytes[SIZE];

// Checks a number, and prints the result.
void check(const char *name, int64_t got, int64_t want);

// Checks that a condition is true, and prints the result.
void check_true(const char *name, bool condition);

// Returns the time of CLOCK_REALTIME in nanoseconds.
int64_t calendar(void);

// Gives each byte of a part of out a value of its own, which seed decides.
void fill(size_t size, uint32_t seed);

// Checks that the first bytes of in are those of out from a place on.
void check_same(const char *name, size_t from, size_t size);

// Checks that some bytes of in have this value.
void check_bytes(const char *name, size_t from, size_t size, uint8_t value);

// The path of a text in a volume, as the kernel wants it.
jet_file_path_t path_of(uint32_t volume, const char *text);

/*
	Calls of the kernel with a path that is a text. They return its result:
	0 or an error number.
*/
int32_t try_open(uint32_t volume, const char *path, uint32_t flags,
                 uint32_t mode, jet_file_status_t *status);
int32_t find(uint32_t volume, const char *path, jet_file_status_t *status);
int32_t make_directory(uint32_t volume, const char *path);
int32_t remove_file(uint32_t volume, const char *path);
int32_t remove_directory(uint32_t volume, const char *path);
int32_t rename_file(uint32_t volume, const char *from, const char *to);
int32_t link_file(uint32_t volume, const char *from, const char *to);

// Opens a file, checks that it is open, and returns its number.
uint32_t open_file(uint32_t volume, const char *path, uint32_t flags);

// Closes it, and checks that.
void close_file(uint32_t id);

/*
	Write bytes of out to a place of a file, and read them to the start of
	in. They return how many bytes these were, or an error number with a
	minus.
*/
int64_t put(uint32_t id, uint64_t offset, size_t from, size_t size);
int64_t get(uint32_t id, uint64_t offset, size_t size);

// Returns the size of an open file.
int64_t size_of(uint32_t id);

// Creates a file with the first bytes of out, and closes it.
void create(uint32_t volume, const char *path, size_t size);

// Writes each byte of the memory block next to the volumes, or looks at them.
// Returns how many of them have changed.
int64_t use_neighbour(bool is_written);

// Checks that all blocks of the volume data are free.
void check_blocks(void);

// The checks: of volumes and of opening, of the contents, and of names.
void test_open(void);
void test_contents(void);
void test_names(void);

// Those with a second thread, and those with P2.
void test_threads(void);
void test_partner(void);

// Creates the worker, which waits for work.
void create_worker(void);

// Lets the thread that calls it run in turn with the other one, which has to do
// the same, or as it did before.
void take_turns(bool is_wanted);

/*
	Lets the worker begin, and returns after delay nanoseconds: if it is
	short enough, in the middle of the call of the kernel.
*/
void start_work(work_e what, uint32_t id, uint64_t offset, size_t size,
                long delay);

// Waits until the worker is done.
void await_work(void);

// Writes one value to all bytes of a part of a file, in one call.
int32_t write_all(uint32_t id, uint64_t offset, size_t size, uint8_t value);

/*
	The checks of a partition that starts again. count_starts() tells how
	often it has started before. The functions restart_...() don't return:
	the partition starts again in the middle of a call of the worker, and
	then checks what has become of it.
*/
uint32_t count_starts(void);
void restart_in_write(void);
void check_after_write(void);
void restart_in_open(void);
void check_after_open(void);

#endif // HELPERS_H
