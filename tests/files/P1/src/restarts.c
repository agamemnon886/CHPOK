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
	The checks of a partition that starts again: the volumes keep their
	files, and nothing stays behind of what the partition was doing with
	them.
*/

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <core/syscall.h>
#include "../../messages.h"
#include "helpers.h"

// The file whose size tells how often P1 has started.
#define STARTS "starts"
// The size of the file that is being written, and a time in the middle of it.
#define LONG_SIZE (120U * BLOCK)
#define MIDDLE 100000L

uint32_t count_starts(void)
{
    jet_file_status_t status = { .size = 0U, .id = NO_FILE };
    jet_file_entry_t entry = { .next = 0U };
    uint32_t id;

    // A volume for this alone: the others count their names.
    if (find(DEEP, STARTS, &status) != 0) {
        for (uint32_t i = 0U; i < NO_VOLUME; i++) {
            id = open_file(i, "", JET_FILE_READ);
            check("SRQ_JET_FILE_003: a volume is empty at first",
                  jet_file_read_directory(id, &entry), ENOENT);
            close_file(id);
        }
    }
    id = open_file(DEEP, STARTS, JET_FILE_WRITE | JET_FILE_CREATE);
    check("  one more start", put(id, status.size, 0U, 1U), 1);
    close_file(id);

    return (uint32_t) status.size;
}

static void restart(void)
{
    RETURN_CODE_TYPE ret;

    (void) fflush(stdout);
    SET_PARTITION_MODE(COLD_START, &ret);
}

void restart_in_write(void)
{
    const uint32_t id = open_file(DATA, "long", NEW);
    const uint32_t gone = open_file(DATA, "gone", NEW);

    check("  a file", write_all(id, 0U, LONG_SIZE, 1U), 0);
    check("  one that is removed, but still open",
          write_all(gone, 0U, 10U * BLOCK, 1U), 0);
    check("  its name", remove_file(DATA, "gone"), 0);
    (void) memset(worker_bytes, 2, SIZE);
    // The worker needs new blocks for all of it, and P1 doesn't wait for that.
    start_work(WORK_WRITE, id, 0U, SIZE, MIDDLE);
    check_true("  the worker is writing", work.is_running);
    restart();
}

void check_after_write(void)
{
    jet_file_status_t status;
    uint32_t id;
    int32_t opened = 0;

    check("SRQ_JET_FILE_004: a volume keeps its files",
          find(DATA, "long", &status), 0);
    check("  the size", (int64_t) status.size, (int64_t) LONG_SIZE);
    for (uint32_t i = 0U; i < JET_FILES_OPEN_MAX; i++) {
        if (jet_file_close(i) == 0) {
            opened++;
        }
    }
    check("SRQ_JET_FILE_028: no file is open after a restart", opened, 0);
    id = open_file(DATA, "long", BOTH);
    check("  the file is read", get(id, 0U, BIG), (int64_t) LONG_SIZE);
    check_bytes("SRQ_JET_FILE_015: nothing of the last write is there", 0U,
                LONG_SIZE, 1U);
    check("  it is written again", write_all(id, 0U, LONG_SIZE, 3U), 0);
    check("  it is read", get(id, 0U, BIG), (int64_t) LONG_SIZE);
    check_bytes("  the new bytes", 0U, LONG_SIZE, 3U);
    close_file(id);
    check("  it is removed", remove_file(DATA, "long"), 0);
    check_blocks();
}

void restart_in_open(void)
{
    char path[] = DEEP_PATH;

    for (uint32_t d = 0U; d < DEEP_COUNT; d++) {
        path[(2U * d) + 1U] = '\0';
        check("  a directory", make_directory(DATA, path), 0);
        if (d < (DEEP_COUNT - 1U)) {
            path[(2U * d) + 1U] = '/';
        }
    }
    create_worker();
    // Nearly all the time, the worker looks for the directory to open it.
    start_work(WORK_OPEN_AGAIN, NO_FILE, 0U, 0U, MIDDLE);
    restart();
}

void check_after_open(void)
{
    jet_file_status_t status;
    int32_t opened = 0;

    check("SRQ_JET_FILE_004: a volume keeps its directories",
          find(DATA, DEEP_PATH, &status), 0);
    for (uint32_t i = 0U; i < JET_FILES_OPEN_MAX; i++) {
        if (try_open(DATA, DEEP_PATH, JET_FILE_READ, 0U, &status) == 0) {
            opened++;
        }
    }
    check("SRQ_JET_FILE_028: after a restart, 32 files can be opened", opened,
          32);
}
