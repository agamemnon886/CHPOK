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
	The checks with P2, which reads the volume data while P1 changes it. The
	window of each partition ends in the middle of what it does.

	MISRA C:2025 Rule 21.10 deviation (this file): the test uses the times
	of <time.h>.
*/

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <core/syscall.h>
#include "../../messages.h"
#include "helpers.h"

// How long P1 changes the file "pattern", and how often it builds DEEP_PATH.
#define CHANGE_TIME (20L * MAJOR_FRAME)
#define TREES 24U
// How many other directories are created before some of these trees.
#define OTHERS 8U
// How many nanoseconds later than others a window of P2 may begin.
#define LATE 30000U
// How often one search is measured.
#define SEARCHES 50U

// A tree of directories for test_walking().
typedef struct {
    // Whether OTHERS directories are created before it.
    bool has_others;
    // Whether its directories are open when they are removed.
    bool is_open;
    uint32_t ids[DEEP_COUNT];
} tree_t;

static QUEUING_PORT_ID_TYPE to_p2;
static QUEUING_PORT_ID_TYPE from_p2;
static const char never_path[] = NEVER_PATH;

static uint32_t ask(uint32_t command)
{
    send_number(to_p2, command);
    return await_number(from_p2);
}

static void test_looking(void)
{
    uint32_t id;

    fill(HELLO_SIZE, 11U);
    create(DATA, "hello", HELLO_SIZE);
    check("SRQ_JET_FILE_001: P2 looks at the volumes", ask(COMMAND_LOOK), 0);
    id = open_file(OTHER, "from-P2", JET_FILE_READ);
    check("SRQ_JET_FILE_010: a file that P2 has written is read",
          get(id, 0U, BIG), (int64_t) HELLO_SIZE);
    check_same("  the same bytes", 0U, HELLO_SIZE);
    close_file(id);
    check("SRQ_JET_FILE_002: P1 can't remove it",
          remove_file(OTHER, "from-P2"), EROFS);
    check("  P1 removes its own file", remove_file(DATA, "hello"), 0);
}

// Writes one value to the whole file, in one call. It is never that of a byte
// that nobody has written.
static int64_t write_pattern(uint32_t id, uint32_t number)
{
    const uint32_t value = 1U + (number % 255U);

    (void) memset(out, (int) value, PATTERN_SIZE);
    return put(id, 0U, 0U, PATTERN_SIZE);
}

static void test_scanning(void)
{
    const int64_t end = calendar() + CHANGE_TIME;
    uint32_t id = open_file(DATA, "pattern", NEW);
    uint32_t number = 0U;
    int32_t wrong = 0;

    check("  the first contents", write_pattern(id, number),
          (int64_t) PATTERN_SIZE);
    send_number(to_p2, COMMAND_SCAN);
    while (calendar() < end) {
        number++;
        if (write_pattern(id, number) != (int64_t) PATTERN_SIZE) {
            wrong++;
        }
        // Now and then, another file takes the name of this one.
        if ((number % 16U) == 0U) {
            jet_file_status_t status;

            (void) jet_file_close(id);
            number++;
            if ((try_open(DATA, "next", NEW, FILE_MODE, &status) != 0)
                || (write_pattern(status.id, number)
                    != (int64_t) PATTERN_SIZE)
                || (rename_file(DATA, "next", "pattern") != 0)) {
                wrong++;
            }
            id = status.id;
        }
    }
    check("SRQ_JET_FILE_011: P1 changes a file all the time", wrong, 0);
    create(DATA, "stop", 0U);
    check_true("SRQ_JET_FILE_015: P2 has seen several of its contents",
               await_number(from_p2) > 3U);
    close_file(id);
    check("  the files are removed", remove_file(DATA, "stop"), 0);
    check("  both", remove_file(DATA, "pattern"), 0);
}

static void test_holding(void)
{
    (void) memset(out, (int) HELD_VALUE, HELLO_SIZE);
    create(DATA, "held", HELLO_SIZE);
    check("  P2 opens a file", ask(COMMAND_HOLD), 0);
    check("SRQ_JET_FILE_022: P1 removes it", remove_file(DATA, "held"), 0);
    (void) memset(out, 1, BIG);
    create(DATA, "one", BIG);
    create(DATA, "two", BIG - (4U * BLOCK));
    check("  the volume is nearly full", remove_file(DATA, "one"), 0);
    check("  but that goes again", remove_file(DATA, "two"), 0);
    check("SRQ_JET_FILE_023: P2 can still read it", ask(COMMAND_CHECK), 0);
    check_blocks();
}

// Creates the other directories, or removes them: the last one goes first.
// Returns how often that went wrong.
static int32_t change_others(bool is_created)
{
    int32_t wrong = 0;

    for (uint32_t i = 0U; i < OTHERS; i++) {
        char name[] = "m0";
        int32_t ret;

        if (is_created) {
            (void) snprintf(name, sizeof(name), "m%u", (unsigned int) i);
            ret = make_directory(DATA, name);
        } else {
            (void) snprintf(name, sizeof(name), "m%u",
                            (unsigned int) (OTHERS - 1U - i));
            ret = remove_directory(DATA, name);
        }
        if (ret != 0) {
            wrong++;
        }
    }

    return wrong;
}

// Creates a tree. Returns how often that went wrong.
static int32_t create_tree(tree_t *tree)
{
    jet_file_status_t status = { .id = NO_FILE };
    char path[] = NEVER_PATH;
    int32_t wrong = 0;

    if (tree->has_others) {
        wrong += change_others(true);
    }
    // The directories, each in the one before.
    for (uint32_t d = 0U; d < DEEP_COUNT; d++) {
        path[(2U * d) + 1U] = '\0';
        if (make_directory(DATA, path) != 0) {
            wrong++;
        }
        if (tree->is_open
            && (try_open(DATA, path, JET_FILE_READ, 0U, &status) != 0)) {
            wrong++;
        }
        tree->ids[d] = status.id;
        path[(2U * d) + 1U] = '/';
    }
    // The file is OTHERS levels higher than P2 looks for it.
    if (tree->has_others) {
        if (try_open(DATA, &never_path[2U * OTHERS], NEW, FILE_MODE, &status)
            != 0) {
            wrong++;
        }
        (void) jet_file_close(status.id);
    }

    return wrong;
}

// Removes a tree, the last directory first. Returns how often that went wrong.
static int32_t remove_tree(const tree_t *tree)
{
    char path[] = DEEP_PATH;
    int32_t wrong = 0;

    if (tree->has_others
        && (remove_file(DATA, &never_path[2U * OTHERS]) != 0)) {
        wrong++;
    }
    for (uint32_t d = DEEP_COUNT; d > 0U; d--) {
        path[(2U * d) - 1U] = '\0';
        if (remove_directory(DATA, path) != 0) {
            wrong++;
        }
    }
    if (tree->has_others) {
        wrong += change_others(false);
    }
    for (uint32_t d = 0U; d < DEEP_COUNT; d++) {
        (void) jet_file_close(tree->ids[d]);
    }

    return wrong;
}

/*
	The window of P2 ends while it is on its way through a tree. Then P1
	removes this tree, and creates the next one.

	In the kernel, a new directory gets the place of the one that was
	removed last. So those of the next tree have the same places again. But
	if others are created first, each one has the place of the one that was
	OTHERS levels deeper. If P2 went on from there, it would end OTHERS
	levels too high, where this tree has the file that is never in the last
	directory.
*/
static void test_walking(void)
{
    const struct timespec frame = { .tv_sec = 0, .tv_nsec = MAJOR_FRAME };
    int32_t wrong = 0;

    send_number(to_p2, COMMAND_WALK);
    for (uint32_t i = 0U; i < TREES; i++) {
        tree_t tree = {
            .has_others = (i % 4U) == 1U, .is_open = (i % 4U) == 2U
        };

        wrong += create_tree(&tree);
        (void) nanosleep(&frame, NULL);
        wrong += remove_tree(&tree);
    }
    check("SRQ_JET_FILE_022: P1 removes directories all the time", wrong, 0);
    create(DATA, "stop", 0U);
    check_true("SRQ_JET_FILE_020: P2 has lost some of them on its way",
               await_number(from_p2) > 2U);
    check("  the file is removed", remove_file(DATA, "stop"), 0);
}

/*
	P1 does what takes the kernel longest: with many names in one directory,
	and with files that are copied. Returns what P2 answers to a command
	that it carries out meanwhile.
*/
static uint32_t work_during(uint32_t command)
{
    const int64_t end = calendar() + CHANGE_TIME;
    const uint32_t id = open_file(DATA, "copied", NEW);
    const uint32_t empty = open_file(DEEP, "n001", JET_FILE_READ);
    jet_file_entry_t entry;
    int32_t wrong = 0;
    uint32_t answer;

    (void) memset(out, 1, BIG);
    send_number(to_p2, command);
    while (calendar() < end) {
        // To find no name in a directory, the kernel looks at all names.
        entry.next = 0U;
        if ((jet_file_read_directory(empty, &entry) != ENOENT)
            || (rename_file(DEEP, "n000", "other") != 0)
            || (rename_file(DEEP, "other", "n000") != 0)
            || (remove_directory(DEEP, "n249") != 0)
            || (make_directory(DEEP, "n249") != 0)
            || (put(id, 500U, 0U, 20000U) != 20000)
            || (get(id, 0U, 20000U) != 20000)) {
            wrong++;
        }
    }
    create(DATA, "stop", 0U);
    answer = await_number(from_p2);
    check("SRQ_JET_FILE_011: P1 works on files all the time", wrong, 0);
    close_file(id);
    close_file(empty);
    check("  the files are removed", remove_file(DATA, "stop"), 0);
    check("  both", remove_file(DATA, "copied"), 0);

    return answer;
}

// Returns how long the kernel looks at least for the next name in a directory
// that has none: it goes through all names of the volume.
static int64_t time_of_search(uint32_t id)
{
    int64_t least = CHANGE_TIME;

    for (uint32_t i = 0U; i < SEARCHES; i++) {
        jet_file_entry_t entry = { .next = 0U };
        const int64_t start = calendar();
        int64_t duration;

        (void) jet_file_read_directory(id, &entry);
        duration = calendar() - start;
        if (duration < least) {
            least = duration;
        }
    }

    return least;
}

// Like work_during(), with nothing but such searches: nearly each window of P1
// ends in the middle of one.
static void test_searching(void)
{
    const uint32_t empty = open_file(DEEP, "n001", JET_FILE_READ);
    const int64_t least = time_of_search(empty);
    const int64_t end = calendar() + CHANGE_TIME;
    uint32_t late;

    send_number(to_p2, COMMAND_WATCH);
    while (calendar() < end) {
        jet_file_entry_t entry = { .next = 0U };

        (void) jet_file_read_directory(empty, &entry);
    }
    create(DATA, "stop", 0U);
    late = await_number(from_p2);
    (void) printf("A search takes %lld ns, the windows of P2 begin up to %u ns "
                  "later\n", (long long) least, (unsigned int) late);
    check_true("SRQ_JET_FILE_031: the windows of P2 don't wait for a search",
               (int64_t) late < (least / 2));
    close_file(empty);
    check("  the file is removed", remove_file(DATA, "stop"), 0);
}

static void test_windows(void)
{
    char path[] = "n000";
    int32_t wrong = 0;
    uint32_t late;

    for (uint32_t i = 0U; i < NAMES; i++) {
        (void) snprintf(path, sizeof(path), "n%03u", (unsigned int) i);
        if (make_directory(DEEP, path) != 0) {
            wrong++;
        }
    }
    check("  250 directories", wrong, 0);
    late = work_during(COMMAND_WATCH);
    (void) printf("The windows of P2 begin up to %u ns later\n",
                  (unsigned int) late);
    check_true("SRQ_JET_FILE_031: that hardly delays the windows of P2",
               late < LATE);
    test_searching();
    check_true("SRQ_JET_FILE_026: P2 has read the names several times",
               work_during(COMMAND_LIST) > 1U);
    for (uint32_t i = 0U; i < NAMES; i++) {
        (void) snprintf(path, sizeof(path), "n%03u", (unsigned int) i);
        (void) remove_directory(DEEP, path);
    }
}

static void test_restart_of_p2(void)
{
    create(DATA, "held", HELLO_SIZE);
    check("  P2 opens a file", ask(COMMAND_RESTART), 0);
    check("  P1 removes it", remove_file(DATA, "held"), 0);
    check("  P2 has started again", await_number(from_p2), COMMAND_RESTART);
    // Its file was closed by that, and so its blocks are free again.
    check_blocks();
}

static void test_end_of_p2(void)
{
    const struct timespec frames = {
        .tv_sec = 0, .tv_nsec = 20L * MAJOR_FRAME
    };

    create(DATA, "held", HELLO_SIZE);
    check("  P2 opens a file", ask(COMMAND_HOLD), 0);
    check("  P1 removes it", remove_file(DATA, "held"), 0);
    // Its main() returns, and P2 becomes idle. That also closes its file.
    send_number(to_p2, COMMAND_QUIT);
    (void) nanosleep(&frames, NULL);
    check_blocks();
}

void test_partner(void)
{
    to_p2 = create_port("TO_P2", SOURCE);
    from_p2 = create_port("FROM_P2", DESTINATION);
    test_looking();
    test_scanning();
    test_holding();
    test_walking();
    test_windows();
    test_restart_of_p2();
    test_end_of_p2();
}
