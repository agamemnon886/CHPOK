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
	The helpers of P1 of the test of files.

	MISRA C:2025 Rule 21.10 deviation (this file): the test uses the
	calendar time of <time.h>.
*/

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/memblocks.h>
#include <core/syscall.h>
#include "helpers.h"

#define SECOND 1000000000LL
// The size of the volume data.
#define DATA_SIZE (256U * BLOCK)

int32_t fails;
uint8_t out[BIG];
uint8_t in[BIG];

void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

void check_true(const char *name, bool condition)
{
    int64_t got = 0;

    if (condition) {
        got = 1;
    }
    check(name, got, 1);
}

int64_t calendar(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_REALTIME, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

void fill(size_t size, uint32_t seed)
{
    uint32_t value = seed;

    for (size_t i = 0U; i < size; i++) {
        // A simple generator of numbers that look random.
        value = (value * 1103515245U) + 12345U;
        out[i] = (uint8_t) (value >> 16U);
    }
}

void check_same(const char *name, size_t from, size_t size)
{
    check(name, memcmp(in, &out[from], size), 0);
}

void check_bytes(const char *name, size_t from, size_t size, uint8_t value)
{
    int64_t wrong = 0;

    for (size_t i = from; i < (from + size); i++) {
        if (in[i] != value) {
            wrong++;
        }
    }
    check(name, wrong, 0);
}

jet_file_path_t path_of(uint32_t volume, const char *text)
{
    const jet_file_path_t path = {
        .bytes = text, .length = strlen(text), .volume = volume
    };

    return path;
}

int32_t try_open(uint32_t volume, const char *path, uint32_t flags,
                 uint32_t mode, jet_file_status_t *status)
{
    const jet_file_path_t place = path_of(volume, path);

    return jet_file_open(&place, flags, mode, status);
}

int32_t find(uint32_t volume, const char *path, jet_file_status_t *status)
{
    const jet_file_path_t place = path_of(volume, path);

    return jet_file_find(&place, status);
}

int32_t make_directory(uint32_t volume, const char *path)
{
    const jet_file_path_t place = path_of(volume, path);

    return jet_file_make_directory(&place, DIRECTORY_MODE);
}

int32_t remove_file(uint32_t volume, const char *path)
{
    const jet_file_path_t place = path_of(volume, path);

    return jet_file_remove(&place, false);
}

int32_t remove_directory(uint32_t volume, const char *path)
{
    const jet_file_path_t place = path_of(volume, path);

    return jet_file_remove(&place, true);
}

int32_t rename_file(uint32_t volume, const char *from, const char *to)
{
    const jet_file_path_t old_place = path_of(volume, from);
    const jet_file_path_t new_place = path_of(volume, to);

    return jet_file_rename(&old_place, &new_place);
}

int32_t link_file(uint32_t volume, const char *from, const char *to)
{
    const jet_file_path_t old_place = path_of(volume, from);
    const jet_file_path_t new_place = path_of(volume, to);

    return jet_file_link(&old_place, &new_place);
}

uint32_t open_file(uint32_t volume, const char *path, uint32_t flags)
{
    jet_file_status_t status = { .id = NO_FILE };

    check("  a file is opened",
          try_open(volume, path, flags, FILE_MODE, &status), 0);
    return status.id;
}

void close_file(uint32_t id)
{
    check("  a file is closed", jet_file_close(id), 0);
}

int64_t put(uint32_t id, uint64_t offset, size_t from, size_t size)
{
    jet_file_part_t part = { .offset = offset, .size = size };
    const int32_t ret = jet_file_write(id, &out[from], &part);
    int64_t result = (int64_t) part.size;

    if (ret != 0) {
        result = -(int64_t) ret;
    }

    return result;
}

int64_t get(uint32_t id, uint64_t offset, size_t size)
{
    jet_file_part_t part = { .offset = offset, .size = size };
    const int32_t ret = jet_file_read(id, in, &part);
    int64_t result = (int64_t) part.size;

    if (ret != 0) {
        result = -(int64_t) ret;
    }

    return result;
}

int64_t size_of(uint32_t id)
{
    jet_file_status_t status = { .size = 0U };

    check("  the status of an open file", jet_file_get_status(id, &status), 0);
    return (int64_t) status.size;
}

int32_t write_all(uint32_t id, uint64_t offset, size_t size, uint8_t value)
{
    jet_file_part_t part = { .offset = offset, .size = size };

    (void) memset(out, value, size);
    return jet_file_write(id, out, &part);
}

void check_blocks(void)
{
    jet_file_status_t status = { .id = NO_FILE };

    // A file with all blocks of the volume can only be made if they are free.
    (void) try_open(DATA, "all", NEW, FILE_MODE, &status);
    check("SRQ_JET_FILE_023: all blocks are free",
          jet_file_resize(status.id, DATA_SIZE), 0);
    (void) jet_file_close(status.id);
    (void) remove_file(DATA, "all");
}

int64_t use_neighbour(bool is_written)
{
    MEMORY_BLOCK_NAME_TYPE name = "neighbour";
    MEMORY_BLOCK_STATUS_TYPE status = {
        .MEMORY_BLOCK_ADDR = NULL, .MEMORY_BLOCK_SIZE = 0
    };
    RETURN_CODE_TYPE ret;
    int64_t wrong = 0;

    GET_MEMORY_BLOCK_STATUS(name, &status, &ret);
    check("  the memory block next to the volumes", ret, NO_ERROR);
    for (uint32_t i = 0U; i < (uint32_t) status.MEMORY_BLOCK_SIZE; i++) {
        // No file of the test has such bytes.
        const APEX_BYTE value = (APEX_BYTE) (i ^ (i >> 8U));

        if (is_written) {
            status.MEMORY_BLOCK_ADDR[i] = value;
        } else if (status.MEMORY_BLOCK_ADDR[i] != value) {
            wrong++;
        } else {
            // It is still the same.
        }
    }

    return wrong;
}

void create(uint32_t volume, const char *path, size_t size)
{
    const uint32_t id = open_file(volume, path, NEW);

    check("  its contents are written", put(id, 0U, 0U, size), (int64_t) size);
    close_file(id);
}
