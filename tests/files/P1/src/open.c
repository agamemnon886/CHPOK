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
	The checks of volumes, of opening files and of their status.

	MISRA C:2025 Rule 11.6 deviation (this file): a bad address is a number
	that is converted to a pointer.
*/

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <core/syscall.h>
#include "helpers.h"

// A path that is longer than any may be.
#define TOO_LONG (JET_FILE_PATH_MAX + 1U)
// All permission bits that a file keeps, and one more.
#define ALL_MODES 0x1fffU

// Names with 63 and with 64 characters.
#define NAME_63 \
    "a-name-with-63-characters-------------------------------------x"
#define NAME_64 NAME_63 "y"

static void test_volumes(void)
{
    static const char *const names[] = { "data", "small", "other", "deep" };
    jet_volume_status_t status;

    for (uint32_t i = 0U; i < NO_VOLUME; i++) {
        (void) memset(&status, 1, sizeof(status));
        check("SRQ_JET_FILE_001: a volume", jet_volume_get_status(i, &status),
              0);
        check("  its name", strcmp(status.name, names[i]), 0);
        check_true("SRQ_JET_FILE_002: whether it can be changed",
                   (status.may_write != 0U) == (i != OTHER));
    }
    check("SRQ_JET_FILE_001: no more volumes",
          jet_volume_get_status(NO_VOLUME, &status), ENOENT);
    check("SRQ_JET_MEM_006: volume, a bad address of the status",
          jet_volume_get_status(DATA, BAD_ADDRESS), EFAULT);
}

/*
	The first two files of a new volume, which are open with the same
	number, one after the other. What the kernel has noted for the first one
	doesn't count for the second one.
*/
static void test_first_files(void)
{
    uint32_t id;

    fill(4U * BLOCK, 12U);
    create(DATA, "first", 2U * BLOCK);
    id = open_file(DATA, "second", NEW);
    check("  other bytes", put(id, 0U, 2U * BLOCK, 2U * BLOCK),
          2 * (int64_t) BLOCK);
    close_file(id);

    id = open_file(DATA, "first", JET_FILE_READ);
    check("  the second block", get(id, BLOCK, BLOCK), (int64_t) BLOCK);
    check_same("  its bytes", BLOCK, BLOCK);
    close_file(id);
    id = open_file(DATA, "second", JET_FILE_READ);
    check("SRQ_JET_FILE_010: the same block of another file",
          get(id, BLOCK, BLOCK), (int64_t) BLOCK);
    check_same("  its bytes", 3U * BLOCK, BLOCK);
    close_file(id);
    check("  the files are removed", remove_file(DATA, "first"), 0);
    check("  both", remove_file(DATA, "second"), 0);
}

static void test_create(void)
{
    jet_file_status_t first = { .id = NO_FILE };
    jet_file_status_t second = { .id = NO_FILE };
    const int64_t before = calendar();
    int64_t after;

    check("SRQ_JET_FILE_007: no file is created without being asked for",
          try_open(DATA, "new", BOTH, FILE_MODE, &first), ENOENT);
    check("SRQ_JET_FILE_007: a file is created",
          try_open(DATA, "new", BOTH | JET_FILE_CREATE, ALL_MODES, &first), 0);
    after = calendar();
    check("SRQ_JET_FILE_017: it is a file", first.kind, JET_FILE_REGULAR);
    check("  without contents", (int64_t) first.size, 0);
    check("  with its permissions", first.mode, JET_FILE_MODE_ALL);
    check("  and one name", first.links, 1);
    check_true("SRQ_JET_FILE_018: it was created now",
               (first.modified >= before) && (first.modified <= after));
    check("  and has been read then", first.accessed, first.modified);
    check("  and got its name then", first.changed, first.modified);

    check("SRQ_JET_FILE_007: it isn't created twice",
          try_open(DATA, "new", NEW, FILE_MODE, &second), EEXIST);
    check("SRQ_JET_FILE_006: it is opened instead",
          try_open(DATA, "new", BOTH | JET_FILE_CREATE, FILE_MODE, &second),
          0);
    check_true("  the same file", second.file == first.file);
    check("  with its old permissions", second.mode, JET_FILE_MODE_ALL);
    check_true("SRQ_JET_FILE_008: each time is another number",
               second.id != first.id);
    close_file(second.id);
    check("SRQ_JET_FILE_006: EXCLUSIVE alone means nothing",
          try_open(DATA, "new", JET_FILE_READ | JET_FILE_EXCLUSIVE, FILE_MODE,
                   &second), 0);
    close_file(second.id);

    fill(BLOCK, 1U);
    check("  contents", put(first.id, 0U, 0U, BLOCK), (int64_t) BLOCK);
    check("SRQ_JET_FILE_017: the status has the size", size_of(first.id),
          (int64_t) BLOCK);
    check("SRQ_JET_FILE_006: a file is opened without its contents",
          try_open(DATA, "new", JET_FILE_WRITE | JET_FILE_TRUNCATE, FILE_MODE,
                   &second), 0);
    check("  it is empty", (int64_t) second.size, 0);
    check("  for everybody", size_of(first.id), 0);
    check_true("SRQ_JET_FILE_018: that is a change of the contents",
               second.modified > first.modified);
    close_file(second.id);
    close_file(first.id);
}

static void test_root(void)
{
    jet_file_status_t status = { .id = NO_FILE };

    check("SRQ_JET_FILE_020: an empty path is the root directory",
          find(DATA, "", &status), 0);
    check("  a directory", status.kind, JET_FILE_DIRECTORY);
    check("  where everything is allowed", status.mode, 0x1ff);
    check("SRQ_JET_FILE_006: a directory can be opened for reading",
          try_open(DATA, "", JET_FILE_READ, 0U, &status), 0);
    check("SRQ_JET_FILE_010: a directory has no bytes to read",
          get(status.id, 0U, 1U), -EISDIR);
    close_file(status.id);
    check("SRQ_JET_FILE_006: a directory can't be opened for writing",
          try_open(DATA, "", JET_FILE_WRITE, 0U, &status), EISDIR);
    check("  nor truncated",
          try_open(DATA, "", JET_FILE_READ | JET_FILE_TRUNCATE, 0U, &status),
          EISDIR);
    check("  nor created as a file",
          try_open(DATA, "", JET_FILE_READ | JET_FILE_CREATE, 0U, &status),
          EISDIR);
}

static void test_permissions(void)
{
    jet_file_status_t status = { .id = NO_FILE };

    // Who creates a file may use it, whatever its permissions are.
    check("SRQ_JET_FILE_027: a file that can only be read",
          try_open(DATA, "only-read", NEW, JET_FILE_MODE_READ, &status), 0);
    close_file(status.id);
    check("  reading it",
          try_open(DATA, "only-read", JET_FILE_READ, 0U, &status), 0);
    close_file(status.id);
    check("  not writing it",
          try_open(DATA, "only-read", JET_FILE_WRITE, 0U, &status), EACCES);
    check("  nor emptying it",
          try_open(DATA, "only-read", JET_FILE_READ | JET_FILE_TRUNCATE, 0U,
                   &status), EACCES);
    check("SRQ_JET_FILE_027: a file that can only be written",
          try_open(DATA, "only-write", NEW, JET_FILE_MODE_WRITE, &status), 0);
    close_file(status.id);
    check("  writing it",
          try_open(DATA, "only-write", JET_FILE_WRITE, 0U, &status), 0);
    close_file(status.id);
    check("  not reading it",
          try_open(DATA, "only-write", JET_FILE_READ, 0U, &status), EACCES);
    check("  they are removed", remove_file(DATA, "only-read"), 0);
    check("  both", remove_file(DATA, "only-write"), 0);
}

static void test_read_only(void)
{
    jet_file_status_t status = { .id = NO_FILE };

    check("SRQ_JET_FILE_002: no file is created on a volume for reading",
          try_open(OTHER, "new", JET_FILE_READ | JET_FILE_CREATE, FILE_MODE,
                   &status), EROFS);
    check("SRQ_JET_FILE_006: a file that isn't there",
          try_open(OTHER, "new", JET_FILE_READ, FILE_MODE, &status), ENOENT);
    check("SRQ_JET_FILE_002: nothing is opened there for writing",
          try_open(OTHER, "", JET_FILE_WRITE, FILE_MODE, &status), EROFS);
    check("  nor truncated",
          try_open(OTHER, "", JET_FILE_READ | JET_FILE_TRUNCATE, FILE_MODE,
                   &status), EROFS);
    check("  nor created as a directory", make_directory(OTHER, "new"),
          EROFS);
    check("  nor removed", remove_file(OTHER, "new"), EROFS);
    check("  nor renamed", rename_file(OTHER, "new", "other"), EROFS);
    check("  nor linked", link_file(OTHER, "new", "other"), EROFS);
}

static void test_many(void)
{
    jet_file_status_t status;
    uint32_t ids[JET_FILES_OPEN_MAX];
    uint64_t seen = 0U;
    int32_t opened = 0;

    for (uint32_t i = 0U; i < JET_FILES_OPEN_MAX; i++) {
        ids[i] = NO_FILE;
        if (try_open(DATA, "new", JET_FILE_READ, 0U, &status) == 0) {
            ids[i] = status.id;
            seen |= 1ULL << status.id;
            opened++;
        }
    }
    check("SRQ_JET_FILE_008: 32 files at the same time", opened, 32);
    check("  each has a number of its own", (int64_t) seen, 0xffffffffLL);
    check("  but not one more",
          try_open(DATA, "new", JET_FILE_READ, 0U, &status), EMFILE);
    close_file(ids[7]);
    check("  after one is closed, one more",
          try_open(DATA, "new", JET_FILE_READ, 0U, &status), 0);
    check("  with its number", status.id, ids[7]);
    for (uint32_t i = 0U; i < JET_FILES_OPEN_MAX; i++) {
        (void) jet_file_close(ids[i]);
    }
}

static void test_numbers(void)
{
    jet_file_entry_t entry = { .next = 0U };
    jet_file_status_t status;
    const uint32_t reads = open_file(DATA, "new", JET_FILE_READ);
    const uint32_t writes = open_file(DATA, "new", JET_FILE_WRITE);

    check("SRQ_JET_FILE_009: a file for reading isn't written",
          put(reads, 0U, 0U, 1U), -EBADF);
    check("  nor resized", jet_file_resize(reads, 0U), EBADF);
    check("SRQ_JET_FILE_009: a file for writing isn't read",
          get(writes, 0U, 1U), -EBADF);
    check("  nor as a directory", jet_file_read_directory(writes, &entry),
          EBADF);
    check("SRQ_JET_FILE_019: a file is stored", jet_file_sync(reads), 0);
    close_file(reads);
    close_file(writes);
    check("SRQ_JET_FILE_009: a file isn't closed twice",
          jet_file_close(reads), EBADF);
    check("  nor used after that", jet_file_sync(reads), EBADF);
    check("  nor asked for its status", jet_file_get_status(reads, &status),
          EBADF);
    check("  no file has the number 32", jet_file_close(JET_FILES_OPEN_MAX),
          EBADF);
    check("  nor the largest one", jet_file_sync(NO_FILE), EBADF);
}

static void test_addresses(void)
{
    jet_file_status_t status = { .id = NO_FILE };
    jet_file_path_t path = path_of(DATA, "new");
    uint32_t id;

    check("SRQ_JET_MEM_006: open, a bad address of the status",
          jet_file_open(&path, JET_FILE_READ, 0U, BAD_ADDRESS), EFAULT);
    check("  of the path",
          jet_file_open(BAD_ADDRESS, JET_FILE_READ, 0U, &status), EFAULT);
    path.bytes = BAD_ADDRESS;
    check("  of its bytes",
          jet_file_open(&path, JET_FILE_READ, 0U, &status), EFAULT);
    check("SRQ_JET_MEM_006: find, a bad address of the bytes",
          jet_file_find(&path, &status), EFAULT);
    path = path_of(DATA, "new");
    check("  of the status", jet_file_find(&path, BAD_ADDRESS), EFAULT);

    id = open_file(DATA, "new", BOTH);
    {
        jet_file_part_t part = { .offset = 0U, .size = 1U };

        check("SRQ_JET_MEM_006: read, a bad address of the data",
              jet_file_read(id, BAD_ADDRESS, &part), EFAULT);
        check("  of the part", jet_file_read(id, in, BAD_ADDRESS), EFAULT);
        check("SRQ_JET_MEM_006: write, a bad address of the data",
              jet_file_write(id, BAD_ADDRESS, &part), EFAULT);
        check("  of the part", jet_file_write(id, out, BAD_ADDRESS), EFAULT);
        part.size = 0U;
        check("SRQ_JET_FILE_010: nothing is read: no address counts",
              jet_file_read(id, BAD_ADDRESS, &part), 0);
        check("SRQ_JET_FILE_011: nothing is written: the same",
              jet_file_write(id, BAD_ADDRESS, &part), 0);
    }
    check("SRQ_JET_MEM_006: status, a bad address",
          jet_file_get_status(id, BAD_ADDRESS), EFAULT);
    check("SRQ_JET_MEM_006: directory, a bad address",
          jet_file_read_directory(id, BAD_ADDRESS), EFAULT);
    close_file(id);
}

static void test_paths(void)
{
    static char text[TOO_LONG];
    jet_file_path_t path = { .bytes = text, .length = TOO_LONG,
                             .volume = DATA };
    jet_file_status_t status;

    // No name in it is too long.
    (void) memset(text, 'a', sizeof(text));
    for (size_t i = 1U; i < TOO_LONG; i += 2U) {
        text[i] = '/';
    }
    check("SRQ_JET_FILE_020: a path with 1024 bytes",
          jet_file_find(&path, &status), ENAMETOOLONG);
    path.length = JET_FILE_PATH_MAX;
    check("  one with 1023 bytes is looked for",
          jet_file_find(&path, &status), ENOENT);
    check("SRQ_JET_FILE_001: a path in no volume",
          find(NO_VOLUME, "new", &status), ENOENT);

    check("SRQ_JET_FILE_020: a name with 63 bytes",
          try_open(DATA, NAME_63, NEW, FILE_MODE, &status), 0);
    close_file(status.id);
    check("  it is found", find(DATA, NAME_63, &status), 0);
    check("  a name with 64 bytes", find(DATA, NAME_64, &status),
          ENAMETOOLONG);
    check("  it is removed", remove_file(DATA, NAME_63), 0);
    check("SRQ_JET_FILE_020: capital letters are others",
          find(DATA, "New", &status), ENOENT);
    check("  a name that only begins the same", find(DATA, "ne", &status),
          ENOENT);
    check("SRQ_JET_FILE_020: an empty name in front",
          find(DATA, "/new", &status), ENOENT);
    check("  between two others", find(DATA, "new//new", &status), ENOTDIR);
    check("  a slash at the end means nothing", find(DATA, "new/", &status),
          0);
    // Without the NUL and what is behind it, this would be a file.
    path.bytes = "new\0" "x";
    path.length = 5U;
    check("SRQ_JET_FILE_020: no name has a NUL",
          jet_file_find(&path, &status), ENOENT);
    check("SRQ_JET_FILE_020: a file has no files in it",
          find(DATA, "new/new", &status), ENOTDIR);
}

void test_open(void)
{
    test_volumes();
    test_first_files();
    test_create();
    test_root();
    test_permissions();
    test_read_only();
    test_many();
    test_numbers();
    test_addresses();
    test_paths();
    check("  the file of these checks is removed", remove_file(DATA, "new"),
          0);
}
