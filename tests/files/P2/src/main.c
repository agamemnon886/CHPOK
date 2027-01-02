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
 * Modified by Kirill Brazhnikov, 2027-01-02: fewer than half of the reads of a
 * file that P1 writes to may take long, not fewer than a quarter.
 */

/*
	Test of the files on volumes, in a POSIX partition that may only read
	the volumes of P1. One of them has another name here.

	P2 does what P1 wants (messages.h), with calls of the kernel. A check is
	named after the requirement that it verifies. The last line is
	"P2 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 21.10 deviation (this file): the test uses the times
	of <time.h>.
*/

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <core/syscall.h>
#include "../../messages.h"

// The volumes, in the order of config.xml.
#define SHARED 0U
#define OTHER 1U
#define DEEP 2U
#define NO_VOLUME 3U

// The permission bits of a file: 600 as an octal number.
#define FILE_MODE 0x180U

#define SECOND 1000000000LL
// Longer than any interrupt, and shorter than the window of another partition.
#define GAP 500000
// How often list() searches an empty directory between two lists.
#define SEARCHES 50U

static int32_t fails;
static uint8_t bytes[PATTERN_SIZE + 1U];

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

static void check_true(const char *name, bool condition)
{
    int64_t got = 0;

    if (condition) {
        got = 1;
    }
    check(name, got, 1);
}

static jet_file_path_t path_of(uint32_t volume, const char *text)
{
    const jet_file_path_t path = {
        .bytes = text, .length = strlen(text), .volume = volume
    };

    return path;
}

static int32_t try_open(uint32_t volume, const char *path, uint32_t flags,
                        uint32_t *id)
{
    const jet_file_path_t place = path_of(volume, path);
    jet_file_status_t status = { .id = 0U };
    const int32_t ret = jet_file_open(&place, flags, FILE_MODE, &status);

    *id = status.id;
    return ret;
}

static int32_t find(uint32_t volume, const char *path)
{
    const jet_file_path_t place = path_of(volume, path);
    jet_file_status_t status;

    return jet_file_find(&place, &status);
}

// Reads a file from its start to bytes. Returns how many bytes it has.
static int64_t get(uint32_t id, size_t size)
{
    jet_file_part_t part = { .offset = 0U, .size = size };
    const int32_t ret = jet_file_read(id, bytes, &part);
    int64_t result = (int64_t) part.size;

    if (ret != 0) {
        result = -(int64_t) ret;
    }

    return result;
}

// The same bytes as those of fill() of P1.
static void fill(uint8_t *to, size_t size, uint32_t seed)
{
    uint32_t value = seed;

    for (size_t i = 0U; i < size; i++) {
        value = (value * 1103515245U) + 12345U;
        to[i] = (uint8_t) (value >> 16U);
    }
}

static void look(void)
{
    static const char *const names[] = { "shared", "other", "deep" };
    static uint8_t hello[HELLO_SIZE];
    jet_file_part_t part = { .offset = 0U, .size = HELLO_SIZE };
    jet_volume_status_t status;
    jet_file_status_t before = { .accessed = 0 };
    jet_file_status_t after = { .accessed = 0 };
    jet_file_path_t path;
    uint32_t id = 0U;

    for (uint32_t i = 0U; i < NO_VOLUME; i++) {
        check("SRQ_JET_FILE_001: a volume of P2",
              jet_volume_get_status(i, &status), 0);
        check("  its name", strcmp(status.name, names[i]), 0);
        check_true("SRQ_JET_FILE_002: whether it can be changed",
                   (status.may_write != 0U) == (i == OTHER));
    }
    check("  no more volumes", jet_volume_get_status(NO_VOLUME, &status),
          ENOENT);

    fill(hello, HELLO_SIZE, 11U);
    check("SRQ_JET_FILE_006: a file of P1",
          try_open(SHARED, "hello", JET_FILE_READ, &id), 0);
    check("  its status", jet_file_get_status(id, &before), 0);
    check("  is read", get(id, sizeof(bytes)), (int64_t) HELLO_SIZE);
    check("  the same bytes", memcmp(bytes, hello, HELLO_SIZE), 0);
    check("  its status", jet_file_get_status(id, &after), 0);
    check("SRQ_JET_FILE_002: that changes nothing on the volume",
          after.accessed, before.accessed);
    check("SRQ_JET_FILE_009: it isn't written",
          jet_file_write(id, hello, &part), EBADF);
    check("  it is closed", jet_file_close(id), 0);
    check("SRQ_JET_FILE_002: it isn't opened for writing",
          try_open(SHARED, "hello", JET_FILE_WRITE, &id), EROFS);
    check("  and not removed", find(SHARED, "hello"), 0);
    path = path_of(SHARED, "hello");
    check("  although P2 tries it", jet_file_remove(&path, false), EROFS);
    check("SRQ_JET_FILE_026: a directory of P1",
          try_open(SHARED, "", JET_FILE_READ, &id), 0);
    {
        jet_file_entry_t entry = { .next = 0U };

        check("  its status", jet_file_get_status(id, &before), 0);
        check("  its first name", jet_file_read_directory(id, &entry), 0);
        check("  is right", strcmp(entry.name, "hello"), 0);
        check("  its status", jet_file_get_status(id, &after), 0);
        check("SRQ_JET_FILE_002: that changes nothing either", after.accessed,
              before.accessed);
    }
    check("  it is closed", jet_file_close(id), 0);

    check("SRQ_JET_FILE_007: P2 creates a file on its own volume",
          try_open(OTHER, "from-P2", JET_FILE_WRITE | JET_FILE_CREATE, &id),
          0);
    check("  it is written", jet_file_write(id, hello, &part), 0);
    check("  it is closed", jet_file_close(id), 0);
}

static int64_t now(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_MONOTONIC, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

// Reads the file "pattern" again and again. Returns how many contents it had.
static uint32_t scan(void)
{
    uint32_t reads = 0U;
    uint32_t long_reads = 0U;
    uint32_t versions = 0U;
    uint8_t last = 0U;
    int32_t missing = 0;
    int32_t mixed = 0;

    while (find(SHARED, "stop") == ENOENT) {
        uint32_t id = 0U;

        if (try_open(SHARED, "pattern", JET_FILE_READ, &id) != 0) {
            missing++;
        } else {
            const int64_t start = now();

            if (get(id, sizeof(bytes)) != (int64_t) PATTERN_SIZE) {
                mixed++;
            }
            reads++;
            // Some reads are interrupted by the end of the window.
            if ((now() - start) > GAP) {
                long_reads++;
            }
            // All bytes are the same if each one is equal to the next one.
            if (memcmp(bytes, &bytes[1], PATTERN_SIZE - 1U) != 0) {
                mixed++;
            }
            if (bytes[0] != last) {
                last = bytes[0];
                versions++;
            }
            (void) jet_file_close(id);
        }
    }
    check("SRQ_JET_FILE_025: the file is always there", missing, 0);
    check("SRQ_JET_FILE_015: no read has bytes of two writes", mixed, 0);
    /*
	P1 is nearly always in the middle of a write when its window ends. If P2
	waited for the end of this write, all of its reads would take long. So
	less than half of them may: with COVERAGE=1, there are only six.
    */
    check_true("SRQ_JET_FILE_016: P2 doesn't wait for its end",
               (long_reads * 2U) < reads);
    return versions;
}

static void hold(uint32_t *id)
{
    check("  P2 opens the file held",
          try_open(SHARED, "held", JET_FILE_READ, id), 0);
}

static void check_held(uint32_t id)
{
    jet_file_status_t status = { .links = 1U };

    check("SRQ_JET_FILE_023: the file has no name", find(SHARED, "held"),
          ENOENT);
    check("  but P2 reads it", get(id, sizeof(bytes)), (int64_t) HELLO_SIZE);
    check("  its first byte", bytes[0], HELD_VALUE);
    check("  all others", memcmp(bytes, &bytes[1], HELLO_SIZE - 1U), 0);
    check("  its status", jet_file_get_status(id, &status), 0);
    check("  it has no name", status.links, 0);
    check("  it is closed", jet_file_close(id), 0);
}

/*
	Looks again and again for a file that is never there. Returns how often
	it got lost: a directory of the path was removed meanwhile.
*/
static uint32_t walk(void)
{
    uint32_t lost = 0U;
    int32_t wrong = 0;

    while (find(SHARED, "stop") == ENOENT) {
        const int32_t ret = find(SHARED, NEVER_PATH);

        if (ret == ESTALE) {
            lost++;
        } else if (ret != ENOENT) {
            wrong++;
        } else {
            // The file wasn't there, or a directory of the path.
        }
    }
    check("SRQ_JET_FILE_020: each search comes to its end", wrong, 0);
    return lost;
}

// Returns by how many nanoseconds the beginnings of the windows differ.
static uint32_t watch(void)
{
    int64_t last = now();
    int64_t first = 0;
    int64_t earliest = 0;
    int64_t latest = 0;

    while (find(SHARED, "stop") == ENOENT) {
        // Only the end of a window makes such a gap.
        int64_t next = now();

        while ((next - last) < GAP) {
            last = next;
            next = now();
        }
        if (first == 0) {
            first = next;
        } else {
            // All windows would begin at the same place of a major frame.
            const int64_t place =
                ((next - first) + (MAJOR_FRAME / 2)) % MAJOR_FRAME;

            if ((earliest == 0) || (place < earliest)) {
                earliest = place;
            }
            if (place > latest) {
                latest = place;
            }
        }
        last = next;
    }

    latest -= earliest;

    return (uint32_t) latest;
}

/*
	Reads all names of the volume deep again and again, and looks for some
	in an empty directory, which is a long search. Returns how often it has
	read all of them.
*/
static uint32_t list(void)
{
    jet_file_entry_t entry;
    uint32_t times = 0U;
    uint32_t root = 0U;
    uint32_t empty = 0U;
    int32_t wrong = 0;

    check("  the root directory", try_open(DEEP, "", JET_FILE_READ, &root), 0);
    check("  an empty one", try_open(DEEP, "n001", JET_FILE_READ, &empty), 0);
    while (find(SHARED, "stop") == ENOENT) {
        uint32_t count = 0U;

        entry.next = 0U;
        while (jet_file_read_directory(root, &entry) == 0) {
            // The first and the last one come and go.
            if ((strcmp(entry.name, "n000") > 0)
                && (strcmp(entry.name, "n249") < 0)) {
                count++;
            }
        }
        if (count != (NAMES - 2U)) {
            wrong++;
        }
        for (uint32_t i = 0U; i < SEARCHES; i++) {
            entry.next = 0U;
            if (jet_file_read_directory(empty, &entry) != ENOENT) {
                wrong++;
            }
        }
        times++;
    }
    check("SRQ_JET_FILE_026: each name that stays is told once", wrong, 0);
    check("  the directories are closed", jet_file_close(root), 0);
    check("  both", jet_file_close(empty), 0);

    return times;
}

int main(void)
{
    const QUEUING_PORT_ID_TYPE from_p1 = create_port("FROM_P1", DESTINATION);
    const QUEUING_PORT_ID_TYPE to_p1 = create_port("TO_P1", SOURCE);
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    uint32_t command = 0U;
    uint32_t held = 0U;

    GET_PARTITION_STATUS(&status, &ret);
    if (status.START_CONDITION == PARTITION_RESTART) {
        check("SRQ_JET_FILE_028: after a restart, no file is open",
              jet_file_close(0U), EBADF);
        send_number(to_p1, COMMAND_RESTART);
    }

    while (command != COMMAND_QUIT) {
        uint32_t answer = 0U;

        command = await_number(from_p1);
        switch (command) {
        case COMMAND_LOOK:
            look();
            break;
        case COMMAND_SCAN:
            answer = scan();
            break;
        case COMMAND_HOLD:
        case COMMAND_RESTART:
            hold(&held);
            break;
        case COMMAND_CHECK:
            check_held(held);
            break;
        case COMMAND_WALK:
            answer = walk();
            break;
        case COMMAND_WATCH:
            answer = watch();
            break;
        case COMMAND_LIST:
            answer = list();
            break;
        default:
            // The test ends.
            break;
        }
        if (command != COMMAND_QUIT) {
            send_number(to_p1, answer);
        }
        if (command == COMMAND_RESTART) {
            (void) fflush(stdout);
            SET_PARTITION_MODE(COLD_START, &ret);
        }
    }

    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
