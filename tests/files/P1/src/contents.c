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

// The checks of the contents of files: reading, writing and resizing.

#include <errno.h>
#include <string.h>
#include <core/syscall.h>
#include "helpers.h"

// The blocks of the volume small, and its size.
#define SMALL_BLOCKS 4U
#define SMALL_SIZE (SMALL_BLOCKS * BLOCK)
// How many random operations there are, and how large the file gets by them.
#define OPERATIONS 400U
#define RANDOM_SIZE (40U * BLOCK)

static void test_reading(void)
{
    const uint32_t id = open_file(DATA, "text", NEW);

    fill(BIG, 2U);
    check("SRQ_JET_FILE_011: a part is written", put(id, 0U, 0U, 3000U), 3000);
    check("  the file has its size", size_of(id), 3000);
    check("SRQ_JET_FILE_010: all of it is read", get(id, 0U, 3000U), 3000);
    check_same("  the same bytes", 0U, 3000U);
    check("SRQ_JET_FILE_010: a part in one block", get(id, 100U, 50U), 50);
    check_same("  the same bytes", 100U, 50U);
    check("  a part over the end of a block", get(id, 1000U, 100U), 100);
    check_same("  the same bytes", 1000U, 100U);
    check("  a part in front of the last one", get(id, 10U, 2000U), 2000);
    check_same("  the same bytes", 10U, 2000U);
    check("SRQ_JET_FILE_010: only what is there", get(id, 2900U, 500U), 100);
    check_same("  the same bytes", 2900U, 100U);
    check("  nothing at the end", get(id, 3000U, 10U), 0);
    check("  nor behind it", get(id, 5000U, 10U), 0);
    check("  nor at the last place of all", get(id, UINT64_MAX, 10U), 0);
    check("SRQ_JET_FILE_010: no bytes", get(id, 0U, 0U), 0);
    close_file(id);
}

/*
	Two numbers of the same file. What the kernel has noted for the first
	one doesn't count any more after the other one has changed the file.
*/
static void test_two_numbers(void)
{
    const uint32_t id = open_file(DATA, "text", BOTH);
    const uint32_t other = open_file(DATA, "text", BOTH);
    const uint32_t taker = open_file(DATA, "taker", NEW);

    check("  five blocks", put(id, 0U, 0U, 5U * BLOCK), 5 * (int64_t) BLOCK);
    check("  the last one is read", get(id, 4U * BLOCK, BLOCK),
          (int64_t) BLOCK);
    check("  the file gets shorter", jet_file_resize(other, BLOCK), 0);
    check("  another one gets the blocks",
          put(taker, 0U, 10U * BLOCK, 4U * BLOCK), 4 * (int64_t) BLOCK);
    check("  the file gets longer again",
          put(other, BLOCK, 20U * BLOCK, 4U * BLOCK), 4 * (int64_t) BLOCK);
    check("SRQ_JET_FILE_010: the first number reads the new bytes",
          get(id, 4U * BLOCK, BLOCK), (int64_t) BLOCK);
    check_same("  each byte is right", 23U * BLOCK, BLOCK);
    close_file(taker);
    close_file(other);
    check("  the file is the same as before", jet_file_resize(id, 0U), 0);
    check("  again", put(id, 0U, 0U, 3000U), 3000);
    close_file(id);
    check("  the other file is removed", remove_file(DATA, "taker"), 0);
}

static void test_overwriting(void)
{
    const uint32_t id = open_file(DATA, "text", BOTH);

    // The file has the bytes 0 to 2999 of out.
    check("SRQ_JET_FILE_011: bytes in one block are changed",
          put(id, 500U, 7000U, 20U), 20);
    (void) memcpy(&out[500], &out[7000], 20U);
    check("  the size stays", size_of(id), 3000);
    check("  the file is read", get(id, 0U, 4000U), 3000);
    check_same("  nothing else has changed", 0U, 3000U);

    check("SRQ_JET_FILE_011: bytes in two blocks are changed",
          put(id, 1000U, 8000U, 100U), 100);
    (void) memcpy(&out[1000], &out[8000], 100U);
    check("  from the first block on", put(id, 0U, 9000U, 2048U), 2048);
    (void) memcpy(out, &out[9000], 2048U);
    check("  over the end of the file", put(id, 1500U, 12000U, 4000U), 4000);
    (void) memcpy(&out[1500], &out[12000], 4000U);
    check("  it has its new size", size_of(id), 5500);
    check("  the file is read", get(id, 0U, 6000U), 5500);
    check_same("  each byte is right", 0U, 5500U);

    // Each part of the first two blocks goes on where the one before ended.
    for (uint64_t at = 0U; at < 5000U; at += 1250U) {
        check("SRQ_JET_FILE_011: one part behind the other",
              put(id, at, 20000U + at, 1250U), 1250);
    }
    check("  the file is read", get(id, 0U, 5000U), 5000);
    check_same("  each byte is right", 20000U, 5000U);
    close_file(id);
}

static void test_gaps(void)
{
    const uint32_t id =
        open_file(DATA, "text", BOTH | JET_FILE_TRUNCATE);

    check("SRQ_JET_FILE_011: bytes behind the end of an empty file",
          put(id, 2500U, 0U, 10U), 10);
    check("  the size", size_of(id), 2510);
    check("  the file is read", get(id, 0U, 3000U), 2510);
    check_bytes("SRQ_JET_FILE_012: what nobody has written is 0", 0U, 2500U,
                0U);
    check("SRQ_JET_FILE_011: behind the end, in the same block",
          put(id, 2600U, 0U, 10U), 10);
    check("  the gap is read", get(id, 2510U, 90U), 90);
    check_bytes("SRQ_JET_FILE_012: it is 0", 0U, 90U, 0U);

    // Bytes that were cut off don't come back.
    check("  a block with other bytes", put(id, 0U, 0U, 1000U), 1000);
    check("SRQ_JET_FILE_014: a file gets shorter", jet_file_resize(id, 100U),
          0);
    check("  the size", size_of(id), 100);
    check("SRQ_JET_FILE_014: and longer again", jet_file_resize(id, 900U), 0);
    check("  the new end is read", get(id, 100U, 1000U), 800);
    check_bytes("SRQ_JET_FILE_012: it is 0", 0U, 800U, 0U);
    check("  a file gets shorter", jet_file_resize(id, 100U), 0);
    check("  bytes behind the end", put(id, 200U, 0U, 1U), 1);
    check("  the gap is read", get(id, 100U, 100U), 100);
    check_bytes("SRQ_JET_FILE_012: it is 0", 0U, 100U, 0U);
    close_file(id);
}

static void test_resizing(void)
{
    jet_file_status_t before = { .modified = 0 };
    jet_file_status_t after = { .modified = 0 };
    const uint32_t id =
        open_file(DATA, "text", BOTH | JET_FILE_TRUNCATE);

    check("  five blocks", put(id, 0U, 0U, 5U * BLOCK), 5 * (int64_t) BLOCK);
    check("  the status", jet_file_get_status(id, &before), 0);
    check("SRQ_JET_FILE_014: in the middle of a block",
          jet_file_resize(id, 2100U), 0);
    check("  the status", jet_file_get_status(id, &after), 0);
    check("  the size", (int64_t) after.size, 2100);
    check_true("SRQ_JET_FILE_018: a shorter file is changed",
               (after.modified > before.modified)
               && (after.changed == after.modified));
    check("  at the end of a block", jet_file_resize(id, 2U * BLOCK), 0);
    check("  the size", size_of(id), 2 * (int64_t) BLOCK);
    check("  the rest is read", get(id, 0U, 3000U), 2 * (int64_t) BLOCK);
    check_same("  each byte is right", 0U, 2U * BLOCK);
    check("  the status", jet_file_get_status(id, &before), 0);
    check("SRQ_JET_FILE_014: to the same size",
          jet_file_resize(id, 2U * BLOCK), 0);
    check("  the status", jet_file_get_status(id, &after), 0);
    check_true("SRQ_JET_FILE_018: that counts as a change",
               after.modified > before.modified);
    check("SRQ_JET_FILE_014: longer by three blocks",
          jet_file_resize(id, 5U * BLOCK), 0);
    check("  the new blocks are read", get(id, 2U * BLOCK, BIG),
          3 * (int64_t) BLOCK);
    check_bytes("SRQ_JET_FILE_012: they are 0", 0U, 3U * BLOCK, 0U);
    check("SRQ_JET_FILE_014: to nothing", jet_file_resize(id, 0U), 0);
    check("  nothing is there", get(id, 0U, 1U), 0);
    check("  once more", jet_file_resize(id, 0U), 0);
    check("SRQ_JET_FILE_005: no file is longer than its volume",
          jet_file_resize(id, (256U * BLOCK) + 1U), EFBIG);
    check("  nor is anything written behind that",
          put(id, (256U * BLOCK) + 1U, 0U, 1U), -EFBIG);
    check("  nor at the last place of all", put(id, UINT64_MAX, 0U, 1U),
          -EFBIG);
    close_file(id);
}

static void test_appending(void)
{
    jet_file_part_t part = { .offset = 5U, .size = 700U };
    const uint32_t id = open_file(DATA, "text", BOTH | JET_FILE_APPEND);
    const uint32_t other = open_file(DATA, "text", BOTH);

    check("SRQ_JET_FILE_013: at the end of an empty file",
          jet_file_write(id, out, &part), 0);
    check("  the place doesn't count", (int64_t) part.offset, 0);
    check("  all is written", (int64_t) part.size, 700);
    check("  another one writes, too", put(other, 700U, 700U, 100U), 100);
    part.offset = 5U;
    part.size = 3000U;
    check("SRQ_JET_FILE_013: at the new end",
          jet_file_write(id, &out[800], &part), 0);
    check("  the place is told", (int64_t) part.offset, 800);
    check("  the file is read", get(id, 0U, BIG), 3800);
    check_same("  each byte is right", 0U, 3800U);
    close_file(id);
    close_file(other);
}

static void test_times(void)
{
    jet_file_status_t first = { .modified = 0 };
    jet_file_status_t second = { .modified = 0 };
    jet_file_status_t third = { .modified = 0 };
    const uint32_t id = open_file(DATA, "text", BOTH);

    check("  the status", jet_file_get_status(id, &first), 0);
    check("  a byte is read", get(id, 0U, 1U), 1);
    check("  the status", jet_file_get_status(id, &second), 0);
    check_true("SRQ_JET_FILE_018: it was read",
               second.accessed > first.accessed);
    check("  but not changed", second.modified, first.modified);
    check("  a byte is written", put(id, 0U, 0U, 1U), 1);
    check("  the status", jet_file_get_status(id, &third), 0);
    check_true("SRQ_JET_FILE_018: it was changed",
               third.modified > second.modified);
    check("  its status, too", third.changed, third.modified);
    check("  but not read", third.accessed, second.accessed);
    check("  nothing is read", get(id, 0U, 0U), 0);
    check("  nothing is written", put(id, 0U, 0U, 0U), 0);
    check("  the status", jet_file_get_status(id, &first), 0);
    check_true("SRQ_JET_FILE_018: that doesn't count",
               (first.accessed == third.accessed) && (first.modified ==
               third.modified));
    close_file(id);
}

static void test_full(void)
{
    const uint32_t id = open_file(SMALL, "full", NEW);
    const uint32_t other = open_file(SMALL, "other", NEW);

    fill(BIG, 3U);
    check("SRQ_JET_FILE_005: a volume takes what fits",
          put(id, 0U, 0U, SMALL_SIZE + 500U), (int64_t) SMALL_SIZE);
    check("  nothing more", put(id, SMALL_SIZE, 0U, 1U), -ENOSPC);
    check("  nor in another file", put(other, 0U, 0U, 1U), -ENOSPC);
    check("  whose size stays", size_of(other), 0);
    check("  nor as a longer one", jet_file_resize(other, 1U), ENOSPC);
    check("SRQ_JET_FILE_011: bytes in one block are changed in a full volume",
          put(id, 1100U, 5000U, 100U), 100);
    (void) memcpy(&out[1100], &out[5000], 100U);
    check("  of those in two blocks, the ones in the first",
          put(id, 2000U, 6000U, 100U), 48);
    (void) memcpy(&out[2000], &out[6000], 48U);
    check("  the others after them", put(id, 2048U, 6048U, 52U), 52);
    (void) memcpy(&out[2048], &out[6048], 52U);
    check("  the file is read", get(id, 0U, BIG), (int64_t) SMALL_SIZE);
    check_same("  each byte is right", 0U, SMALL_SIZE);

    // One block is free now, and then the last one has room for 24 bytes.
    check("  a file gets shorter", jet_file_resize(id, 3U * BLOCK), 0);
    check("SRQ_JET_FILE_011: with one free block, the first two of three",
          put(id, 0U, 7000U, 3U * BLOCK), (int64_t) BLOCK);
    (void) memcpy(out, &out[7000], BLOCK);
    check("  a block is used", put(other, 0U, 0U, 1000U), 1000);
    check("  what fits behind it", put(other, 1000U, 1000U, 100U), 24);
    check("SRQ_JET_FILE_005: a gap that doesn't fit",
          put(other, 3000U, 0U, 10U), -ENOSPC);
    check("  the size stays", size_of(other), (int64_t) BLOCK);
    check("  the file is read", get(id, 0U, BIG), 3 * (int64_t) BLOCK);
    check_same("  each byte is right", 0U, 3U * BLOCK);
    close_file(id);
    close_file(other);
    check("  both are removed", remove_file(SMALL, "full"), 0);
    check("  the other one", remove_file(SMALL, "other"), 0);
    create(SMALL, "again", SMALL_SIZE);
    check("SRQ_JET_FILE_023: all blocks were free again",
          remove_file(SMALL, "again"), 0);
}

// All blocks of two volumes, which are next to each other in RAM.
static void test_next_volume(void)
{
    const uint32_t id = open_file(DATA, "all", NEW);
    const uint32_t next = open_file(SMALL, "all", NEW);

    check("  a volume is filled", write_all(id, 0U, BIG, 1U), 0);
    check("  to the end", write_all(id, BIG, BIG, 2U), 0);
    check("  the next one, too", write_all(next, 0U, SMALL_SIZE, 3U), 0);
    check("  the first half", get(id, 0U, BIG), (int64_t) BIG);
    check_bytes("SRQ_JET_FILE_032: a volume has its own RAM", 0U, BIG, 1U);
    check("  the second half", get(id, BIG, BIG), (int64_t) BIG);
    check_bytes("  its bytes", 0U, BIG, 2U);
    check("  the next volume", get(next, 0U, BIG), (int64_t) SMALL_SIZE);
    check_bytes("  its bytes", 0U, SMALL_SIZE, 3U);
    close_file(id);
    close_file(next);
    check("  the files are removed", remove_file(DATA, "all"), 0);
    check("  both", remove_file(SMALL, "all"), 0);
}

// Returns a random number that is less than limit.
static size_t random_below(size_t limit)
{
    static uint32_t value = 4711U;
    size_t number;

    value = (value * 1103515245U) + 12345U;
    number = value;
    return (number >> 8U) % limit;
}

/*
	Random operations on a file, whose contents are also kept in memory. The
	first error counts only once: all others could follow from it.
*/
static void test_random(void)
{
    static uint8_t model[RANDOM_SIZE];
    const uint32_t ids[] = {
        open_file(DATA, "random", NEW), open_file(DATA, "random", BOTH)
    };
    size_t size = 0U;
    int32_t wrong = 0;

    fill(BIG, 5U);
    for (uint32_t i = 0U; (i < OPERATIONS) && (wrong == 0); i++) {
        const uint32_t id = ids[random_below(2U)];
        const size_t at = random_below(RANDOM_SIZE);
        size_t length = random_below(300U);

        if (random_below(3U) == 0U) {
            length = random_below(RANDOM_SIZE);
        }
        if (length > (RANDOM_SIZE - at)) {
            length = RANDOM_SIZE - at;
        }

        if (random_below(8U) == 0U) {
            if (jet_file_resize(id, at) != 0) {
                wrong++;
            }
            if (at > size) {
                (void) memset(&model[size], 0, at - size);
            }
            size = at;
        } else if (random_below(2U) == 0U) {
            const size_t from = random_below(BIG - length);

            if (put(id, at, from, length) != (int64_t) length) {
                wrong++;
            }
            if ((at > size) && (length != 0U)) {
                (void) memset(&model[size], 0, at - size);
            }
            (void) memcpy(&model[at], &out[from], length);
            if ((length != 0U) && ((at + length) > size)) {
                size = at + length;
            }
        } else {
            size_t there = 0U;

            if (at < size) {
                there = size - at;
            }
            if (there > length) {
                there = length;
            }
            if ((get(id, at, length) != (int64_t) there)
                || (memcmp(in, &model[at], there) != 0)) {
                wrong++;
            }
        }
    }
    check("SRQ_JET_FILE_011: 400 random operations", wrong, 0);
    check("  the size", size_of(ids[0]), (int64_t) size);
    check("  the file is read", get(ids[1], 0U, BIG), (int64_t) size);
    check("  each byte is right", memcmp(in, model, size), 0);
    close_file(ids[0]);
    close_file(ids[1]);
    check("  the file is removed", remove_file(DATA, "random"), 0);
}

void test_contents(void)
{
    test_reading();
    test_two_numbers();
    test_overwriting();
    test_gaps();
    test_resizing();
    test_appending();
    test_times();
    check("  the file of these checks is removed", remove_file(DATA, "text"),
          0);
    test_full();
    test_next_volume();
    test_random();
}
