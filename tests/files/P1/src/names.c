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
	The checks of names and directories.

	MISRA C:2025 Rule 11.6 deviation (this file): a bad address is a number
	that is converted to a pointer.
*/

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <core/syscall.h>
#include "helpers.h"

// How many places for files the volume small has, with the root directory.
#define SMALL_FILES 4U
// The most names of a volume.
#define MOST_NAMES 256U

// Creates a directory with other permissions than make_directory().
static int32_t make_with_mode(const char *path, uint32_t mode)
{
    const jet_file_path_t place = path_of(DATA, path);

    return jet_file_make_directory(&place, mode);
}

static void test_directories(void)
{
    jet_file_status_t before = { .modified = 0 };
    jet_file_status_t after = { .modified = 0 };
    jet_file_status_t status = { .modified = 0 };

    check("  the root directory is found", find(DATA, "", &before), 0);
    check("SRQ_JET_FILE_021: a directory is created",
          make_directory(DATA, "dir"), 0);
    check("  it is found", find(DATA, "dir", &status), 0);
    check("  a directory", status.kind, JET_FILE_DIRECTORY);
    check("  with its permissions", status.mode, DIRECTORY_MODE);
    check("  and one name", status.links, 1);
    check("  the root directory is found", find(DATA, "", &after), 0);
    check_true("SRQ_JET_FILE_018: a new name is a change of the directory",
               after.modified > before.modified);
    check("SRQ_JET_FILE_021: not twice", make_directory(DATA, "dir"), EEXIST);
    check("  nor as the root directory", make_directory(DATA, ""), EEXIST);
    check("  nor in one that isn't there", make_directory(DATA, "no/dir"),
          ENOENT);
    create(DATA, "dir/file", 10U);
    check("  nor in a file", make_directory(DATA, "dir/file/dir"), ENOTDIR);
    check("  nor in the place of a file", make_directory(DATA, "dir/file"),
          EEXIST);
    check("SRQ_JET_FILE_021: a directory in a directory",
          make_directory(DATA, "dir/sub"), 0);
    create(DATA, "dir/sub/file", 20U);
    check("  a file in it is found", find(DATA, "dir/sub/file", &status), 0);
    check("  the right one", (int64_t) status.size, 20);
}

static void test_removing(void)
{
    jet_file_status_t status;

    check("SRQ_JET_FILE_022: a directory isn't removed as a file",
          remove_file(DATA, "dir"), EISDIR);
    check("  nor a file as a directory", remove_directory(DATA, "dir/file"),
          ENOTDIR);
    check("  nor a directory that isn't empty",
          remove_directory(DATA, "dir/sub"), ENOTEMPTY);
    check("  nor the root directory", remove_directory(DATA, ""), EBUSY);
    check("  nor what isn't there", remove_file(DATA, "dir/no"), ENOENT);
    check("SRQ_JET_FILE_022: a file is removed",
          remove_file(DATA, "dir/sub/file"), 0);
    check("  it isn't found any more", find(DATA, "dir/sub/file", &status),
          ENOENT);
    check("SRQ_JET_FILE_022: an empty directory is removed",
          remove_directory(DATA, "dir/sub"), 0);
    check("  it isn't found any more", find(DATA, "dir/sub", &status), ENOENT);
}

static void test_directory_permissions(void)
{
    jet_file_status_t status;

    check("  a directory to look at", make_with_mode("fixed", 0x140U), 0);
    check("SRQ_JET_FILE_027: no file is created in it",
          try_open(DATA, "fixed/file", NEW, FILE_MODE, &status), EACCES);
    check("  nor a directory", make_directory(DATA, "fixed/dir"), EACCES);
    check("  nor a further name", link_file(DATA, "dir/file", "fixed/file"),
          EACCES);
    check("  nor is a file moved there",
          rename_file(DATA, "dir/file", "fixed/file"), EACCES);
    check("  a directory without search", make_with_mode("closed", 0x180U), 0);
    check("SRQ_JET_FILE_027: no path leads through it",
          find(DATA, "closed/file", &status), EACCES);
    check("  nor to a new file",
          try_open(DATA, "closed/file", NEW, FILE_MODE, &status), EACCES);
    check("  nor to a new directory", make_directory(DATA, "closed/dir"),
          EACCES);
    check("  nor to a further name",
          link_file(DATA, "dir/file", "closed/file"), EACCES);

    check("  they are removed", remove_directory(DATA, "fixed"), 0);
    check("  both", remove_directory(DATA, "closed"), 0);
}

static void test_linking(void)
{
    jet_file_status_t before = { .changed = 0 };
    jet_file_status_t first;
    jet_file_status_t second;
    uint32_t id;

    check("  a file", find(DATA, "dir/file", &before), 0);
    check("SRQ_JET_FILE_024: a further name",
          link_file(DATA, "dir/file", "second"), 0);
    check("  the first one", find(DATA, "dir/file", &first), 0);
    check("  the second one", find(DATA, "second", &second), 0);
    check_true("  the same file", first.file == second.file);
    check("  two names", second.links, 2);
    check_true("SRQ_JET_FILE_018: that changes its status",
               second.changed > before.changed);
    check("  but not its contents", second.modified, before.modified);
    id = open_file(DATA, "second", BOTH);
    fill(BIG, 6U);
    check("  it is written", put(id, 0U, 0U, 1500U), 1500);
    close_file(id);
    check("  the directory", find(DATA, "dir", &first), 0);
    check("  the file", find(DATA, "second", &before), 0);
    check("SRQ_JET_FILE_022: the first name is removed",
          remove_file(DATA, "dir/file"), 0);
    check("  the directory", find(DATA, "dir", &second), 0);
    check_true("SRQ_JET_FILE_018: that changes the directory",
               second.modified > first.modified);
    check("  the file", find(DATA, "second", &second), 0);
    check_true("  and the status of the file",
               second.changed > before.changed);
    id = open_file(DATA, "second", JET_FILE_READ);
    check("SRQ_JET_FILE_023: the file is still there", get(id, 0U, BIG), 1500);
    check_same("  with its contents", 0U, 1500U);
    close_file(id);
    check("  the second one", find(DATA, "second", &second), 0);
    check("  one name", second.links, 1);

    check("SRQ_JET_FILE_024: not for a directory", link_file(DATA, "dir", "d"),
          EPERM);
    check("  nor for what isn't there", link_file(DATA, "no", "n"), ENOENT);
    check("  nor in a directory that isn't there",
          link_file(DATA, "second", "no/n"), ENOENT);
    check("  nor behind a file", link_file(DATA, "second/n", "n"), ENOTDIR);
    check("  nor if the name is used", link_file(DATA, "second", "dir"),
          EEXIST);
}

static void test_wrong_paths(void)
{
    const jet_file_path_t good = path_of(DATA, "second");

    check("SRQ_JET_FILE_001: no directory without a volume",
          make_directory(NO_VOLUME, "new"), ENOENT);
    check("  nothing is removed there", remove_file(NO_VOLUME, "new"), ENOENT);
    check("SRQ_JET_MEM_006: link, a bad address of the first path",
          jet_file_link(BAD_ADDRESS, &good), EFAULT);
    check("  of the second one", jet_file_link(&good, BAD_ADDRESS), EFAULT);
    check("SRQ_JET_MEM_006: rename, a bad address of the first path",
          jet_file_rename(BAD_ADDRESS, &good), EFAULT);
    check("  of the second one", jet_file_rename(&good, BAD_ADDRESS), EFAULT);
}

static void test_volumes_apart(void)
{
    const jet_file_path_t from = path_of(DATA, "second");
    const jet_file_path_t to = path_of(SMALL, "second");
    const jet_file_path_t only = path_of(OTHER, "second");

    check("SRQ_JET_FILE_024: no name on another volume",
          jet_file_link(&from, &to), EXDEV);
    check("SRQ_JET_FILE_025: no file goes to another volume",
          jet_file_rename(&from, &to), EXDEV);
    check("SRQ_JET_FILE_002: nor to one for reading",
          jet_file_rename(&from, &only), EROFS);
}

static void test_renaming(void)
{
    jet_file_status_t before;
    jet_file_status_t after;
    uint32_t id;

    check("  a file", find(DATA, "second", &before), 0);
    check("SRQ_JET_FILE_025: a file gets another name",
          rename_file(DATA, "second", "third"), 0);
    check("  the old one is gone", find(DATA, "second", &after), ENOENT);
    check("  the new one", find(DATA, "third", &after), 0);
    check_true("  the same file", after.file == before.file);
    check("SRQ_JET_FILE_025: another directory",
          rename_file(DATA, "third", "dir/third"), 0);
    check("  it is there", find(DATA, "dir/third", &after), 0);

    create(DATA, "old", 100U);
    id = open_file(DATA, "old", JET_FILE_READ);
    check("SRQ_JET_FILE_025: the place of another file",
          rename_file(DATA, "dir/third", "old"), 0);
    check("  the new one is there", find(DATA, "old", &after), 0);
    check_true("  the same file", after.file == before.file);
    check("SRQ_JET_FILE_023: who has the old one open can read it",
          get(id, 0U, BIG), 100);
    check("  the status", jet_file_get_status(id, &after), 0);
    check("  it has no name", after.links, 0);
    close_file(id);

    check("  a second name", link_file(DATA, "old", "same"), 0);
    check("SRQ_JET_FILE_025: two names of a file stay",
          rename_file(DATA, "old", "same"), 0);
    check("  the first one", find(DATA, "old", &after), 0);
    check("  two names", after.links, 2);
    check("  one is removed", remove_file(DATA, "same"), 0);

    check("SRQ_JET_FILE_025: not what isn't there",
          rename_file(DATA, "no", "n"), ENOENT);
    check("  nor behind a file", rename_file(DATA, "old/no", "n"), ENOTDIR);
    check("  nor to a directory that isn't there",
          rename_file(DATA, "old", "no/n"), ENOENT);
    check("  nor behind a file", rename_file(DATA, "old", "old/n"), ENOTDIR);
}

static void test_renaming_directories(void)
{
    jet_file_status_t status;

    check("  a directory", make_directory(DATA, "one"), 0);
    check("  one in it", make_directory(DATA, "one/two"), 0);
    create(DATA, "one/two/file", 30U);
    check("  another directory", make_directory(DATA, "target"), 0);
    check("SRQ_JET_FILE_025: a directory gets another place",
          rename_file(DATA, "one/two", "dir/two"), 0);
    check("  with what is in it", find(DATA, "dir/two/file", &status), 0);
    check("  which doesn't go into the one that is there now",
          rename_file(DATA, "dir", "dir/two/new"), EINVAL);
    check("  the place of an empty directory",
          rename_file(DATA, "dir/two", "target"), 0);
    check("  with what is in it", find(DATA, "target/file", &status), 0);
    check("  not of one that isn't empty",
          rename_file(DATA, "one", "target"), ENOTEMPTY);
    check("  nor of a file", rename_file(DATA, "one", "old"), ENOTDIR);
    check("  nor a file that of a directory", rename_file(DATA, "old", "one"),
          EISDIR);
    check("SRQ_JET_FILE_025: no directory goes into itself",
          rename_file(DATA, "one", "one/new"), EINVAL);
    check("  another one in it", make_directory(DATA, "one/two"), 0);
    check("  nor deeper", rename_file(DATA, "one", "one/two/new"), EINVAL);
    check("  but up again", rename_file(DATA, "one/two", "two"), 0);
    check("  the root directory has its place", rename_file(DATA, "", "new"),
          EBUSY);
    check("  nobody gets it", rename_file(DATA, "old", ""), EBUSY);
    check("  a directory without writing", make_with_mode("fixed", 0x140U), 0);
    check("SRQ_JET_FILE_027: nothing goes there",
          rename_file(DATA, "old", "fixed/old"), EACCES);

    check("  the directories are removed", remove_directory(DATA, "one"), 0);
    check("  another one", remove_directory(DATA, "two"), 0);
    check("  another one", remove_directory(DATA, "fixed"), 0);
    check("  a file", remove_file(DATA, "target/file"), 0);
    check("  its directory", remove_directory(DATA, "target"), 0);
    check("  the last file", remove_file(DATA, "old"), 0);
    check("  the last directory", remove_directory(DATA, "dir"), 0);
}

static void test_listing(void)
{
    static const char *const names[] = { "a", "bb", "ccc", "dir" };
    jet_file_status_t status = { .id = NO_FILE };
    jet_file_entry_t entry = { .next = 0U };
    uint32_t seen[4] = { 0U, 0U, 0U, 0U };
    int32_t count = 0;
    int32_t right = 0;
    uint32_t id;

    create(DATA, "a", 1U);
    create(DATA, "bb", 2U);
    create(DATA, "ccc", 3U);
    check("  a directory", make_directory(DATA, "dir"), 0);
    create(DATA, "dir/hidden", 4U);

    id = open_file(DATA, "", JET_FILE_READ);
    while (jet_file_read_directory(id, &entry) == 0) {
        count++;
        for (uint32_t i = 0U; i < 4U; i++) {
            if (strcmp(entry.name, names[i]) == 0) {
                seen[i]++;
                check("  it is found", find(DATA, names[i], &status), 0);
                if (status.file == entry.file) {
                    right++;
                }
            }
        }
    }
    check("SRQ_JET_FILE_026: four names in the root directory", count, 4);
    check_true("  each one once",
               (seen[0] == 1U) && (seen[1] == 1U) && (seen[2] == 1U) &&
               (seen[3] == 1U));
    check("  with the numbers of their files", right, 4);
    check("  no more after the last one", jet_file_read_directory(id, &entry),
          ENOENT);
    close_file(id);

    id = open_file(DATA, "dir", JET_FILE_READ);
    entry.next = 0U;
    check("SRQ_JET_FILE_026: another directory",
          jet_file_read_directory(id, &entry), 0);
    check("  its name", strcmp(entry.name, "hidden"), 0);
    check("  no more", jet_file_read_directory(id, &entry), ENOENT);
    close_file(id);
    id = open_file(DATA, "a", JET_FILE_READ);
    entry.next = 0U;
    check("SRQ_JET_FILE_026: a file has no names",
          jet_file_read_directory(id, &entry), ENOTDIR);
    close_file(id);

    // A directory that is removed, but still open.
    check("  a directory", make_directory(DATA, "gone"), 0);
    id = open_file(DATA, "gone", JET_FILE_READ);
    check("  it is removed", remove_directory(DATA, "gone"), 0);
    entry.next = 0U;
    check("SRQ_JET_FILE_023: an open directory stays, without names",
          jet_file_read_directory(id, &entry), ENOENT);
    close_file(id);

    check("  the files are removed", remove_file(DATA, "a"), 0);
    check("  another one", remove_file(DATA, "bb"), 0);
    check("  another one", remove_file(DATA, "ccc"), 0);
    check("  another one", remove_file(DATA, "dir/hidden"), 0);
    check("  the directory", remove_directory(DATA, "dir"), 0);
}

static void test_all_names(void)
{
    jet_file_status_t status;
    uint32_t ids[SMALL_FILES - 1U];

    create(SMALL, "1", 10U);
    create(SMALL, "2", 10U);
    create(SMALL, "3", 10U);
    check("SRQ_JET_FILE_005: no more files than the configuration says",
          try_open(SMALL, "4", NEW, FILE_MODE, &status), ENOSPC);
    check("  nor directories", make_directory(SMALL, "4"), ENOSPC);
    check("SRQ_JET_FILE_025: a file gets another name all the same",
          rename_file(SMALL, "3", "4"), 0);
    check("  a name is removed", remove_file(SMALL, "4"), 0);
    check("  a further name for another file", link_file(SMALL, "2", "3"), 0);
    check("SRQ_JET_FILE_005: nor more names", link_file(SMALL, "2", "4"),
          ENOSPC);
    check("  although there is a place for a file",
          try_open(SMALL, "4", NEW, FILE_MODE, &status), ENOSPC);
    check("  the further name is removed", remove_file(SMALL, "3"), 0);
    create(SMALL, "3", 10U);

    // Files without a name take places, too, as long as they are open.
    ids[0] = open_file(SMALL, "1", JET_FILE_READ);
    ids[1] = open_file(SMALL, "2", JET_FILE_READ);
    ids[2] = open_file(SMALL, "3", JET_FILE_READ);
    check("  all names are removed", remove_file(SMALL, "1"), 0);
    check("  the second one", remove_file(SMALL, "2"), 0);
    check("  the third one", remove_file(SMALL, "3"), 0);
    check("SRQ_JET_FILE_023: the files are still there",
          try_open(SMALL, "4", NEW, FILE_MODE, &status), ENOSPC);
    close_file(ids[1]);
    create(SMALL, "4", 10U);
    check("SRQ_JET_FILE_023: after one is closed, there is a place",
          remove_file(SMALL, "4"), 0);
    close_file(ids[0]);
    close_file(ids[2]);
}

// As many names as a volume can have. One of them is there already.
static void test_most_names(void)
{
    char path[] = "f000";
    int32_t wrong = 0;
    int32_t count = 0;
    jet_file_entry_t entry = { .next = 0U };
    uint32_t id;

    for (uint32_t i = 1U; i < MOST_NAMES; i++) {
        (void) snprintf(path, sizeof(path), "f%03u", (unsigned int) i);
        if (make_directory(DEEP, path) != 0) {
            wrong++;
        }
    }
    check("SRQ_JET_FILE_005: 256 names in a volume", wrong, 0);
    check("  not one more", make_directory(DEEP, "more"), ENOSPC);
    id = open_file(DEEP, "", JET_FILE_READ);
    while (jet_file_read_directory(id, &entry) == 0) {
        count++;
    }
    check("SRQ_JET_FILE_026: each of them is told", count, MOST_NAMES);
    close_file(id);
    for (uint32_t i = 1U; i < MOST_NAMES; i++) {
        (void) snprintf(path, sizeof(path), "f%03u", (unsigned int) i);
        if (remove_directory(DEEP, path) != 0) {
            wrong++;
        }
    }
    check("SRQ_JET_FILE_022: all of them are removed", wrong, 0);
}

void test_names(void)
{
    test_directories();
    test_removing();
    test_directory_permissions();
    test_linking();
    test_wrong_paths();
    test_volumes_apart();
    test_renaming();
    test_renaming_directories();
    test_listing();
    test_all_names();
    test_most_names();
}
