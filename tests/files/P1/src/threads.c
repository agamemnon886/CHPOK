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
	The checks with two threads that use the same file at the same time.
	main() has the higher priority: it lets the other thread, the worker,
	call the kernel, and comes in between after a short time. This time
	grows from try to try, so that it hits each part of the call once.

	The functions of libc let the threads of a partition work on files one
	after the other. Here they call the kernel, which has to stay in order
	all the same.
*/

#include <errno.h>
#include <string.h>
#include <core/syscall.h>
#include "helpers.h"

#define MICROSECOND 1000L
// How often and after which times main() comes in between.
#define TRIES 60
#define STEP (7L * MICROSECOND)
#define SHORT_STEP (2L * MICROSECOND)
// How long both threads write, in turn.
#define WRITING_TIME (400L * 1000L * MICROSECOND)
// The same for a single name: the place that matters is short.
#define NAME_TRIES 400
#define NAME_STEP 37L

// How many bytes of worker_bytes have another value.
static int64_t others(size_t from, size_t size, uint8_t value)
{
    int64_t count = 0;

    for (size_t i = from; i < (from + size); i++) {
        if (worker_bytes[i] != value) {
            count++;
        }
    }

    return count;
}

// Creates a file or a directory without a message, and returns the number of
// the open file, or NO_FILE.
static uint32_t create_quietly(const char *path, bool is_directory)
{
    jet_file_status_t status = { .id = NO_FILE };

    if (is_directory) {
        (void) make_directory(DATA, path);
    } else {
        (void) try_open(DATA, path, BOTH | JET_FILE_CREATE, FILE_MODE,
                        &status);
    }

    return status.id;
}

static void test_close(void)
{
    jet_file_status_t status;
    int32_t early = 0;
    int32_t between = 0;
    int32_t wrong = 0;

    for (long i = 1; i <= TRIES; i++) {
        const uint32_t id = create_quietly("file", false);

        if (write_all(id, 0U, SIZE, 1U) != 0) {
            wrong++;
        }
        start_work(WORK_READ, id, 0U, SIZE, i * STEP);
        // The file has no name any more, and isn't to be used any longer.
        if ((remove_file(DATA, "file") != 0) || (jet_file_close(id) != 0)) {
            wrong++;
        }
        // Nobody can use this number now.
        if (jet_file_close(id) != EBADF) {
            wrong++;
        }
        if ((try_open(DATA, "", JET_FILE_READ, 0U, &status) != 0)
            || (jet_file_close(status.id) != 0)) {
            wrong++;
        }
        await_work();
        if (work.ret == EBADF) {
            // The worker hadn't called the kernel yet.
            early++;
        } else if ((work.ret != 0) || (work.part.size != SIZE)
                   || (others(0U, SIZE, 1U) != 0)) {
            wrong++;
        } else if (status.id != id) {
            // As long as the worker reads, no other file gets the number.
            between++;
        } else {
            // It was done already.
        }
    }
    check("SRQ_JET_FILE_030: a file is closed and removed while it is read",
          wrong, 0);
    check_true("  that has happened, and not only before or after it",
               (between > 10) && (early < 20));
    check_blocks();
}

static void test_read(void)
{
    const uint32_t id = open_file(DATA, "file", NEW);
    int32_t olds = 0;
    int32_t news = 0;
    int32_t wrong = 0;

    for (long i = 1; i <= TRIES; i++) {
        if (write_all(id, 0U, SIZE, 1U) != 0) {
            wrong++;
        }
        start_work(WORK_READ, id, 0U, SIZE, i * STEP);
        if (write_all(id, 0U, SIZE, 2U) != 0) {
            wrong++;
        }
        await_work();
        if ((work.ret != 0) || (work.part.size != SIZE)) {
            wrong++;
        } else if (others(0U, SIZE, 1U) == 0) {
            olds++;
        } else if (others(0U, SIZE, 2U) == 0) {
            news++;
        } else {
            wrong++;
        }
    }
    check("SRQ_JET_FILE_015: a file is written while it is read", wrong, 0);
    check_true("  some get all the old bytes, the others all the new ones",
               (olds > 0) && (news > 0));

    olds = 0;
    news = 0;
    for (long i = 1; i <= TRIES; i++) {
        if (write_all(id, 0U, SIZE, 1U) != 0) {
            wrong++;
        }
        // The way to the last block is long.
        start_work(WORK_READ, id, SIZE - 1U, 1U, i * SHORT_STEP);
        if (jet_file_resize(id, BLOCK) != 0) {
            wrong++;
        }
        await_work();
        if ((work.part.size == 1U) && (worker_bytes[0] == 1U)) {
            olds++;
        } else if (work.part.size == 0U) {
            news++;
        } else {
            wrong++;
        }
    }
    check("SRQ_JET_FILE_015: a file gets shorter while it is read", wrong, 0);
    check_true("  some get the last byte, the others nothing",
               (olds > 0) && (news > 0));
    close_file(id);
}

// How the worker changes the file in test_changes().
typedef struct {
    const char *name;
    work_e what;
    uint64_t offset;
    size_t size;
    long step;
} change_t;

static void test_changes(void)
{
    static const change_t changes[] = {
        // Blocks take the place of others.
        { "SRQ_JET_FILE_029: two write, one in many blocks", WORK_WRITE, 0U,
          SIZE, STEP },
        // The way to the block is long, and nothing has to be prepared.
        { "SRQ_JET_FILE_029: two write, one in the last block but one",
          WORK_WRITE, SIZE - (2U * BLOCK), 100U, SHORT_STEP },
        { "SRQ_JET_FILE_029: one writes, the other makes the file shorter",
          WORK_RESIZE, SIZE - (2U * BLOCK), 0U, SHORT_STEP },
        { "SRQ_JET_FILE_029: one writes, the other makes the file longer",
          WORK_RESIZE, 2U * SIZE, 0U, STEP }
    };
    const uint32_t id = open_file(DATA, "file", BOTH);

    for (size_t c = 0U; c < (sizeof(changes) / sizeof(changes[0])); c++) {
        const change_t *change = &changes[c];
        int32_t refused = 0;
        int32_t done = 0;
        int32_t wrong = 0;

        for (long i = 1; i <= TRIES; i++) {
            int64_t length;

            (void) memset(worker_bytes, 2, sizeof(worker_bytes));
            if ((jet_file_resize(id, 0U) != 0)
                || (write_all(id, 0U, SIZE, 1U) != 0)) {
                wrong++;
            }
            start_work(change->what, id, change->offset, change->size,
                       i * change->step);
            if (write_all(id, 0U, 1U, 3U) != 0) {
                wrong++;
            }
            await_work();
            length = get(id, 0U, BIG);
            if (work.ret == 0) {
                done++;
                // If the worker came later, its bytes are all there.
                if ((in[0] != 3U) && (memcmp(in, worker_bytes, SIZE) != 0)) {
                    wrong++;
                }
            } else if (work.ret == EBUSY) {
                refused++;
                (void) memcpy(worker_bytes, in, SIZE);
                if ((length != (int64_t) SIZE) || (in[0] != 3U)
                    || (others(1U, SIZE - 1U, 1U) != 0)) {
                    wrong++;
                }
            } else {
                wrong++;
            }
        }
        check(change->name, wrong, 0);
        check_true("  some are refused, and change nothing",
                   (refused > 0) && (done > 0));
    }
    close_file(id);
    check("  the file is removed", remove_file(DATA, "file"), 0);
    check_blocks();
}

// Both threads open a file at the same time.
static void test_opening(void)
{
    int32_t wrong = 0;

    for (long i = 1; i <= TRIES; i++) {
        uint32_t id;

        (void) create_quietly("d", true);
        start_work(WORK_OPEN, NO_FILE, 0U, 0U, i * SHORT_STEP);
        id = create_quietly("file", false);
        await_work();
        if ((work.ret != 0) || (id == NO_FILE) || (work.id == id)
            || (jet_file_close(id) != 0) || (jet_file_close(work.id) != 0)) {
            wrong++;
        }
        (void) remove_file(DATA, LONG_NAME);
        (void) remove_directory(DATA, "d");
        (void) remove_file(DATA, "file");
    }
    check("SRQ_JET_FILE_008: two threads open a file, with two numbers", wrong,
          0);
}

// main() empties the file while the worker writes to it.
static void test_emptying(void)
{
    const uint32_t id = open_file(DATA, "file", NEW);
    int32_t refused = 0;
    int32_t done = 0;
    int32_t wrong = 0;

    (void) memset(worker_bytes, 2, sizeof(worker_bytes));
    for (long i = 1; i <= TRIES; i++) {
        jet_file_status_t status = { .id = NO_FILE };
        int64_t length;

        if (write_all(id, 0U, SIZE, 1U) != 0) {
            wrong++;
        }
        start_work(WORK_WRITE, id, 0U, SIZE, i * STEP);
        if ((try_open(DATA, "file", JET_FILE_WRITE | JET_FILE_TRUNCATE, 0U,
                      &status) != 0)
            || (jet_file_close(status.id) != 0)) {
            wrong++;
        }
        await_work();
        length = get(id, 0U, BIG);
        if (work.ret == EBUSY) {
            refused++;
            if (length != 0) {
                wrong++;
            }
        } else {
            done++;
            // The worker was done before, or came later.
            if ((work.ret != 0)
                || ((length != 0) && ((length != (int64_t) SIZE)
                    || (memcmp(in, worker_bytes, SIZE) != 0)))) {
                wrong++;
            }
        }
    }
    check("SRQ_JET_FILE_029: one writes, the other empties the file", wrong,
          0);
    check_true("  some are refused, and change nothing",
               (refused > 0) && (done > 0));
    close_file(id);
    check("  the file is removed", remove_file(DATA, "file"), 0);
    check_blocks();
}

// Counts the blocks of in whose first byte has another value.
static int64_t other_blocks(uint8_t value)
{
    int64_t count = 0;

    for (size_t i = 0U; i < SIZE; i += BLOCK) {
        if (in[i] != value) {
            count++;
        }
    }

    return count;
}

/*
	Both threads write all the time, each one to its own file, and take
	turns: so each of them is interrupted in the middle of its changes, and
	goes on in the middle of one of the other.
*/
static void test_two_writers(void)
{
    const uint32_t id = open_file(DATA, "file", NEW);
    const uint32_t other = open_file(DATA, "other", NEW);
    const int64_t end = calendar() + WRITING_TIME;
    uint8_t kept = 0U;
    int32_t refused = 0;
    int32_t done = 0;
    int32_t wrong = 0;

    (void) memset(worker_bytes, 2, sizeof(worker_bytes));
    start_work(WORK_WRITE_AGAIN, other, 0U, SIZE, STEP);
    take_turns(true);
    while (calendar() < end) {
        // 3, 4 or 5: never the value of the last one that was written.
        const uint8_t value = (uint8_t) (3U + (((uint32_t) kept + 1U) % 3U));
        const int32_t ret = write_all(id, 0U, SIZE, value);

        if (ret == 0) {
            kept = value;
            done++;
        } else if (ret == EBUSY) {
            refused++;
        } else {
            wrong++;
        }
        if ((done > 0) && ((get(id, 0U, SIZE) != (int64_t) SIZE)
                           || (other_blocks(kept) != 0))) {
            wrong++;
        }
    }
    work.is_stopped = true;
    take_turns(false);
    await_work();
    check("SRQ_JET_FILE_029: two threads write in turn", wrong, 0);
    check("  both", work.wrong, 0);
    check_true("  each of them is refused, but not always",
               (refused > 0) && (work.refused > 0) && (done > refused));
    check("  the other file", get(other, 0U, BIG), (int64_t) SIZE);
    check("  has its own bytes", other_blocks(2U), 0);
    close_file(id);
    close_file(other);
    check("  the files are removed", remove_file(DATA, "file"), 0);
    check("  both", remove_file(DATA, "other"), 0);
    check_blocks();
}

/*
	The worker reads a directory with one name again and again. main()
	removes this name, and another name in another directory gets its place
	in the kernel at once.
*/
static void test_lost_name(void)
{
    int32_t wrong = 0;
    uint32_t id;

    check("  a directory", make_directory(DATA, "d"), 0);
    id = open_file(DATA, "d", JET_FILE_READ);
    for (long i = 1; i <= NAME_TRIES; i++) {
        (void) jet_file_close(create_quietly("d/x", false));
        start_work(WORK_LIST, id, 0U, 0U, STEP + (i * NAME_STEP));
        if (remove_file(DATA, "d/x") != 0) {
            wrong++;
        }
        (void) create_quietly("y", true);
        await_work();
        // It has found "x" each time, and nothing at last.
        if (work.ret != ENOENT) {
            wrong++;
        }
        (void) remove_directory(DATA, "y");
    }
    check("SRQ_JET_FILE_026: a name is removed while it is told", wrong, 0);
    close_file(id);
    check("  the directory is removed", remove_directory(DATA, "d"), 0);
}

// What the worker does with a path in test_lost_directory().
typedef struct {
    const char *name;
    work_e what;
} path_work_t;

static void test_lost_directory(void)
{
    static const path_work_t works[] = {
        { "SRQ_JET_FILE_020: a directory vanishes while it is searched",
          WORK_FIND },
        { "SRQ_JET_FILE_007: while a file is created in it", WORK_OPEN },
        { "SRQ_JET_FILE_024: while a file gets a name in it", WORK_LINK },
        { "SRQ_JET_FILE_025: while a file is moved there", WORK_RENAME }
    };

    for (size_t w = 0U; w < (sizeof(works) / sizeof(works[0])); w++) {
        int32_t lost[2] = { 0, 0 };
        int32_t wrong = 0;

        for (long i = 1; i <= (2 * TRIES); i++) {
            // Every second time, the directory is open.
            const bool is_open = (i % 2) == 0;
            uint32_t id = NO_FILE;
            int32_t removed;

            (void) jet_file_close(create_quietly("file", false));
            (void) create_quietly("d", true);
            if (is_open) {
                jet_file_status_t status = { .id = NO_FILE };

                (void) try_open(DATA, "d", JET_FILE_READ, 0U, &status);
                id = status.id;
            }
            start_work(works[w].what, NO_FILE, 0U, 0U,
                       ((i + 1) / 2) * SHORT_STEP);
            removed = remove_directory(DATA, "d");
            await_work();
            if (work.ret == ESTALE) {
                lost[i % 2]++;
            } else if ((work.ret == 0) == (removed == 0)) {
                // Either of them has come first, but not both.
                wrong++;
            } else if ((work.ret != 0) && (work.ret != ENOENT)) {
                wrong++;
            } else {
                // One of them has come first.
            }
            // Nothing stays behind.
            (void) jet_file_close(id);
            (void) jet_file_close(work.id);
            (void) remove_file(DATA, LONG_NAME);
            (void) remove_directory(DATA, "d");
            (void) remove_file(DATA, "file");
        }
        check(works[w].name, wrong, 0);
        check_true("  that has happened", lost[1] > 0);
        check_true("  also with a directory that is open", lost[0] > 0);
    }
}

void test_threads(void)
{
    create_worker();
    test_opening();
    test_close();
    test_read();
    test_changes();
    test_emptying();
    test_two_writers();
    test_lost_name();
    test_lost_directory();
}
