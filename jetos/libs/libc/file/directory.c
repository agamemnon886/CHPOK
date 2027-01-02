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

// The functions of libc that read the names in a directory.

/**
 * @file
 * The functions that read the names in a directory.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

_Static_assert((__LIBC_NAME_SIZE == (NAME_MAX + 1)) &&
                   ((unsigned int) __LIBC_NAME_SIZE ==
                    (JET_FILE_NAME_MAX + 1U)),
               "a struct dirent has room for each name");

/**
 * @funcname opendir
 *
 * @description
 * Opens a directory to read the names in it (POSIX). It takes a descriptor, so
 * a partition can have as many open as it has of these. The place of what the
 * library keeps for it is that of the descriptor: no memory is needed for it.
 *
 * @params
 * @table
 * @row{dirname, const char *, [in] The path of the directory.}
 * @endtable
 *
 * @return The directory, or NULL with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{directories, static DIR[], The directories, one for each descriptor}
 * @row{flags, const unsigned int, The flags of open()}
 * @row{dirp, DIR *, The directory}
 * @row{fildes, int, The descriptor}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_OPENDIR_01}: If @p dirname leads to a directory
 *   that the partition may read, and a descriptor is free, @p opendir() shall
 *   open it, so that its first name is read next, and return it.
 *   @traced_from{SRQ_LIBC_FILE_026}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_OPENDIR_02}: If it cannot be opened,
 *   @p opendir() shall set @p errno to the error number for the reason and
 *   return NULL.
 *   @traced_from{SRQ_LIBC_FILE_026, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_OPENDIR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_OPENDIR_01}: If @p{__libc_file_open()} returns 0
 *   for @p dirname and the flags @p{O_RDONLY} and @p{O_DIRECTORY}, @p opendir()
 *   shall set @p fildes of the element of @p directories for the descriptor to
 *   this, its @p next to 0 and its @p is_open to true, and return the address
 *   of the element.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_OPENDIR_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_OPENDIR_02}: If @p{__libc_file_open()} does not
 *   return 0, @p opendir() shall call @p{__libc_result()} once with its result
 *   and return NULL.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_OPENDIR_02}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) O_RDONLY | (unsigned int) O_DIRECTORY}.
 *    @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 * 2. Set @p dirp to @p NULL. @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_02}
 * 3. Set @p fildes to @p{-1}. @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 * 4. If @p{__libc_result(__libc_file_open(dirname, flags, 0U, &fildes))} is
 *    equal to @p{0}: @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_02}
 *    1. Set @p dirp to the address of @p{directories[fildes]}.
 *       @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 *    2. Set @p{dirp->fildes} to @p fildes.
 *       @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 *    3. Set @p{dirp->next} to @p{0U}. @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 *    4. Set @p{dirp->is_open} to @p{true}.
 *       @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01}
 * 5. Return @p dirp. @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_OPENDIR_02}
 *
 * @calls
 * - `__libc_result()`
 * - `__libc_file_open()`
 */
DIR *opendir(const char *dirname)
{
    // One place for each descriptor.
    static DIR directories[OPEN_MAX];
    const unsigned int flags = (unsigned int) O_RDONLY |
                               (unsigned int) O_DIRECTORY;
    DIR *dirp = NULL;
    int fildes = -1;

    if (__libc_result(__libc_file_open(dirname, flags, 0U, &fildes)) == 0) {
        dirp = &directories[fildes];
        dirp->fildes = fildes;
        dirp->next = 0U;
        dirp->is_open = true;
    }

    return dirp;
}

/**
 * @funcname read_root
 *
 * @description
 * Reads the next name in the root directory: that of a volume of the partition.
 * The volumes are in the order of the configuration.
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @row{entry, struct dirent *, [out] The name, and the number of its file.}
 * @endtable
 *
 * @return 0, or ENOENT if there are no more.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{path, const jet_file_path_t, The root directory of the volume}
 * @row{volume, jet_volume_status_t, What the kernel tells about the volume}
 * @row{status, jet_file_status_t, What it tells about this directory}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_ROOT_01}: If a volume of the partition has
 *   not been read yet, @p read_root() shall store its name in the partition and
 *   the number of its root directory at @p{entry}, note that the next one comes
 *   then, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_027, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_ROOT_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_ROOT_02}: If all volumes have been read,
 *   @p read_root() shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_ROOT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_ROOT_01}: If @p jet_volume_get_status()
 *   returns 0 for the volume @p next of @p{dirp}, and @p jet_file_find() for
 *   its empty path, @p read_root() shall copy the @p name of the volume to
 *   @p d_name at @p{entry}, set @p d_ino to the @p file of the status plus
 *   @p{INODE_FIRST}, add 1 to @p next and return 0.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_ROOT_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_ROOT_02}: If one of them does not return 0,
 *   @p read_root() shall return its result without writing.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_ROOT_02}
 *
 * @design
 * 1. Set @p path to a path with the @p volume @p{dirp->next}, the @p length
 *    @p{0U} and @p NULL in @p bytes. @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_01}
 * 2. Call @p jet_volume_get_status() with the arguments @p{dirp->next} and the
 *    address of @p volume, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_02}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_02}
 *    1. Call @p jet_file_find() with the addresses of @p path and @p{status},
 *       and store the result in @p error.
 * 4. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_01}
 *    1. Set @p{entry->d_ino} to @p{(ino_t) status.file + INODE_FIRST}.
 *    2. Call @p strcpy() with the arguments @p{entry->d_name} and
 *       @p{volume.name}, and discard the result.
 *    3. Increment @p{dirp->next}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ROOT_02}
 *
 * @calls
 * - jet_volume_get_status()
 * - jet_file_find()
 * - strcpy()
 */
static int read_root(DIR *dirp, struct dirent *entry)
{
    const jet_file_path_t path = {
        .bytes = NULL, .length = 0U, .volume = dirp->next
    };
    jet_volume_status_t volume;
    jet_file_status_t status;
    int error = jet_volume_get_status(dirp->next, &volume);

    if (error == 0) {
        error = jet_file_find(&path, &status);
    }
    if (error == 0) {
        entry->d_ino = (ino_t) status.file + INODE_FIRST;
        (void) strcpy(entry->d_name, volume.name);
        dirp->next++;
    }

    return error;
}

/**
 * @funcname read_names
 *
 * @description
 * Reads the next name in a directory on a volume. There are no entries for one
 * dot and two dots.
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @row{id, uint32_t, [in] The number of the open directory in the kernel.}
 * @row{entry, struct dirent *, [out] The name, and the number of its file.}
 * @endtable
 *
 * @return 0, or ENOENT if there are no more.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{name, jet_file_entry_t, What the kernel tells about the name}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_NAMES_01}: If the directory has another
 *   name, @p read_names() shall store it and the number of its file at
 *   @p{entry}, note that the next one comes then, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_NAMES_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_NAMES_02}: If it has none, @p read_names()
 *   shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_NAMES_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_NAMES_01}: If @p jet_file_read_directory()
 *   returns 0 for @p id and the place @p next of @p{dirp}, @p read_names()
 *   shall copy the @p name to @p d_name at @p{entry}, set @p d_ino to its
 *   @p file plus @p{INODE_FIRST} and @p next of @p dirp to the place that the
 *   kernel has stored, and return 0.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_NAMES_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_NAMES_02}: If @p jet_file_read_directory()
 *   does not return 0, @p read_names() shall return its result without writing.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_NAMES_02}
 *
 * @design
 * 1. Set @p name to an entry with the place @p{dirp->next} in @p next and 0 in
 *    all other members. @llrref{LLRQ_LIBC_DIRECTORY_READ_NAMES_01}
 * 2. Call @p jet_file_read_directory() with the arguments @p id and the address
 *    of @p name, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_NAMES_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_NAMES_02}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_DIRECTORY_READ_NAMES_01}
 *    1. Set @p{entry->d_ino} to @p{(ino_t) name.file + INODE_FIRST}.
 *    2. Call @p strcpy() with the arguments @p{entry->d_name} and
 *       @p{name.name}, and discard the result.
 *    3. Set @p{dirp->next} to @p name.next.
 * 4. Return @p error. @llrref{LLRQ_LIBC_DIRECTORY_READ_NAMES_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_NAMES_02}
 *
 * @calls
 * - jet_file_read_directory()
 * - strcpy()
 */
static int read_names(DIR *dirp, uint32_t id, struct dirent *entry)
{
    jet_file_entry_t name = { .next = dirp->next };
    int error = jet_file_read_directory(id, &name);

    if (error == 0) {
        entry->d_ino = (ino_t) name.file + INODE_FIRST;
        (void) strcpy(entry->d_name, name.name);
        dirp->next = name.next;
    }

    return error;
}

/**
 * @funcname read_entry
 *
 * @description
 * Reads the next name in a directory. Two threads that read the same directory
 * get different names.
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @row{entry, struct dirent *, [out] The name, and the number of its file.}
 * @endtable
 *
 * @return 0; ENOENT if there are no more names; EBADF if the directory is not
 *         open.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_ENTRY_01}: If @p dirp is open and has
 *   another name, @p read_entry() shall store it and the number of its file at
 *   @p entry and return 0.
 *   @traced_from{SRQ_LIBC_FILE_027, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01,
 *     LLRQ_LIBC_DIRECTORY_READ_ENTRY_02}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_ENTRY_02}: If @p dirp is open and has no
 *   other name, @p read_entry() shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01,
 *     LLRQ_LIBC_DIRECTORY_READ_ENTRY_02}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READ_ENTRY_03}: If @p dirp is not open,
 *   @p read_entry() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READ_ENTRY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01}: If @p is_open of @p dirp is
 *   true, @p{__libc_file_begin()} does not return NULL for its @p{fildes}, and
 *   the @p type of the descriptor is @p{DESCRIPTOR_ROOT}, @p read_entry() shall
 *   return the result of @p{read_root()}, after one call of
 *   @p{__libc_file_end()}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_ENTRY_01,
 *     HLRQ_LIBC_DIRECTORY_READ_ENTRY_02}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_ENTRY_02}: If @p is_open is true,
 *   @p{__libc_file_begin()} does not return NULL, and the @p type is not
 *   @p{DESCRIPTOR_ROOT}, @p read_entry() shall return the result of
 *   @p read_names() for the @p object of the descriptor, after one call of
 *   @p{__libc_file_end()}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_ENTRY_01,
 *     HLRQ_LIBC_DIRECTORY_READ_ENTRY_02}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READ_ENTRY_03}: If @p is_open is false, or
 *   @p{__libc_file_begin()} returns NULL, @p read_entry() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READ_ENTRY_03}
 *
 * @design
 * 1. Set @p file to @p NULL. @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_03}
 * 2. Set @p error to @p{EBADF}. @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_03}
 * 3. If @p{dirp->is_open} is true: @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_03}
 *    1. Call @p{__libc_file_begin()} with the arguments @p{dirp->fildes} and
 *       the address of @p descriptor, and store the result in @p file.
 * 4. If @p file is not NULL: @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_02}
 *    1. If @p{descriptor.type} is equal to @p{DESCRIPTOR_ROOT}:
 *       @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01}
 *       1. Set @p error to @p{read_root(dirp, entry)}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_02}
 *       1. Set @p error to @p{read_names(dirp, descriptor.object, entry)}.
 *    3. Call @p{__libc_file_end()} with the argument @p{file}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READ_ENTRY_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - read_root()
 * - read_names()
 * - `__libc_file_end()`
 */
static int read_entry(DIR *dirp, struct dirent *entry)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = NULL;
    int error = EBADF;

    if (dirp->is_open) {
        file = __libc_file_begin(dirp->fildes, &descriptor);
    }
    if (file != NULL) {
        if (descriptor.type == DESCRIPTOR_ROOT) {
            error = read_root(dirp, entry);
        } else {
            error = read_names(dirp, descriptor.object, entry);
        }
        __libc_file_end(file);
    }

    return error;
}

/**
 * @funcname readdir
 *
 * @description
 * Gives the next name in a directory (POSIX). It is there until the next call
 * for the same directory.
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @endtable
 *
 * @return The name, or NULL: at the end, with errno as it was, or with the
 *         error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, const int, The error number, or 0}
 * @row{entry, struct dirent *, The name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READDIR_01}: If @p dirp has another name,
 *   @p readdir() shall return the address of a @p{struct dirent} with it and
 *   the number of its file.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READDIR_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READDIR_02}: If @p dirp has no other name,
 *   @p readdir() shall return NULL and leave @p errno as it is.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READDIR_02}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READDIR_03}: If @p dirp is not open,
 *   @p readdir() shall set @p errno to @p{EBADF} and return NULL.
 *   @traced_from{SRQ_LIBC_FILE_027, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READDIR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_READDIR_01}: If @p read_entry() returns 0 for
 *   @p dirp and its @p{entry}, @p readdir() shall return the address of this
 *   @p{entry}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READDIR_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READDIR_02}: If @p read_entry() returns
 *   @p{ENOENT}, @p readdir() shall return NULL without writing to @p{errno}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READDIR_02}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READDIR_03}: If @p read_entry() returns another
 *   number, @p readdir() shall store it in @p errno and return NULL.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READDIR_03}
 *
 * @design
 * 1. Set @p error to @p{read_entry(dirp, &dirp->entry)}.
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_03}
 * 2. Set @p entry to @p NULL. @llrref{LLRQ_LIBC_DIRECTORY_READDIR_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_03}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_DIRECTORY_READDIR_01}
 *    1. Set @p entry to the address of @p{dirp->entry}.
 * 4. Otherwise, if @p error is not equal to @p{ENOENT}:
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_03}
 *    1. Set @p errno to @p error. @llrref{LLRQ_LIBC_DIRECTORY_READDIR_03}
 * 5. Return @p entry. @llrref{LLRQ_LIBC_DIRECTORY_READDIR_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_03}
 *
 * @calls
 * - read_entry()
 * - `__errno_location()`
 */
struct dirent *readdir(DIR *dirp)
{
    const int error = read_entry(dirp, &dirp->entry);
    struct dirent *entry = NULL;

    if (error == 0) {
        entry = &dirp->entry;
    } else if (error != ENOENT) {
        errno = error;
    } else {
        // There are no more names.
    }

    return entry;
}

/**
 * @funcname readdir_r
 *
 * @description
 * Gives the next name in a directory in an object of the caller (POSIX), so
 * that several threads can read the same directory.
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @row{entry, struct dirent *, [out] The name, and the number of its file.}
 * @row{result, struct dirent **, [out] entry, or NULL if there is no name.}
 * @endtable
 *
 * @return 0, also at the end, or the error number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READDIR_R_01}: If @p dirp has another name,
 *   @p readdir_r() shall store it and the number of its file at @p{entry},
 *   store @p entry at @p result and return 0.
 *   @traced_from{SRQ_LIBC_FILE_027, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READDIR_R_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READDIR_R_02}: If @p dirp has no other name,
 *   @p readdir_r() shall store NULL at @p result and return 0.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READDIR_R_02}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_READDIR_R_03}: If @p dirp is not open,
 *   @p readdir_r() shall store NULL at @p result and return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_027}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_READDIR_R_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_READDIR_R_01}: If @p read_entry() returns 0 for
 *   @p dirp and @p{entry}, @p readdir_r() shall store @p entry at @p result and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READDIR_R_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READDIR_R_02}: If @p read_entry() returns
 *   @p{ENOENT}, @p readdir_r() shall store NULL at @p result and return 0.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READDIR_R_02}
 * - @llrid{LLRQ_LIBC_DIRECTORY_READDIR_R_03}: If @p read_entry() returns
 *   another number, @p readdir_r() shall store NULL at @p result and return the
 *   number.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_READDIR_R_03}
 *
 * @design
 * 1. Set @p error to @p{read_entry(dirp, entry)}.
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_03}
 * 2. Set @p{*result} to @p NULL. @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_03}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_01}
 *    1. Set @p{*result} to @p entry.
 * 4. Otherwise, if @p error is equal to @p{ENOENT}:
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_02}
 *    1. Set @p error to @p 0.
 * 5. Return @p error. @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_02},
 *    @llrref{LLRQ_LIBC_DIRECTORY_READDIR_R_03}
 *
 * @calls
 * - read_entry()
 */
int readdir_r(DIR *dirp, struct dirent *entry, struct dirent **result)
{
    int error = read_entry(dirp, entry);

    *result = NULL;
    if (error == 0) {
        *result = entry;
    } else if (error == ENOENT) {
        // There are no more names.
        error = 0;
    } else {
        // It is an error.
    }

    return error;
}

/**
 * @funcname rewinddir
 *
 * @description
 * Lets readdir() begin again with the first name of a directory (POSIX). Names
 * that were added meanwhile are read then, and those that were removed are not.
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_REWINDDIR_01}: If @p dirp is open,
 *   @p rewinddir() shall let the first name of the directory, as it is then, be
 *   read next.
 *   @traced_from{SRQ_LIBC_FILE_028}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_REWINDDIR_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_REWINDDIR_02}: If @p dirp is not open,
 *   @p rewinddir() shall do nothing.
 *   @traced_from{SRQ_LIBC_FILE_028}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_REWINDDIR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_REWINDDIR_01}: If @p{__libc_file_begin()} does
 *   not return NULL for @p fildes of @p{dirp}, @p rewinddir() shall set @p next
 *   of @p dirp to 0 and call @p{__libc_file_end()} once.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_REWINDDIR_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_REWINDDIR_02}: If @p{__libc_file_begin()}
 *   returns NULL, @p rewinddir() shall not write.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_REWINDDIR_02}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p{dirp->fildes} and the
 *    address of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_DIRECTORY_REWINDDIR_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_REWINDDIR_02}
 * 2. If @p file is not NULL: @llrref{LLRQ_LIBC_DIRECTORY_REWINDDIR_01}
 *    1. Set @p{dirp->next} to @p{0U}.
 *    2. Call @p{__libc_file_end()} with the argument @p{file}.
 *
 * @calls
 * - `__libc_file_begin()`
 * - `__libc_file_end()`
 */
void rewinddir(DIR *dirp)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(dirp->fildes, &descriptor);

    if (file != NULL) {
        dirp->next = 0U;
        __libc_file_end(file);
    }
}

/**
 * @funcname closedir
 *
 * @description
 * Closes a directory that opendir() has opened, with its descriptor (POSIX).
 *
 * @params
 * @table
 * @row{dirp, DIR *, [in,out] The directory.}
 * @endtable
 *
 * @return 0, or -1 with EBADF in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIRECTORY_CLOSEDIR_01}: If @p dirp is open, @p closedir()
 *   shall close it, free its descriptor and return 0.
 *   @traced_from{SRQ_LIBC_FILE_029}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_CLOSEDIR_01}
 * - @hlrid{HLRQ_LIBC_DIRECTORY_CLOSEDIR_02}: If @p dirp is not open any more,
 *   @p closedir() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_DIRECTORY_CLOSEDIR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIRECTORY_CLOSEDIR_01}: If @p is_open of @p dirp is true,
 *   @p closedir() shall set it to false and return the result of @p close() for
 *   its @p{fildes}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_CLOSEDIR_01}
 * - @llrid{LLRQ_LIBC_DIRECTORY_CLOSEDIR_02}: If @p is_open of @p dirp is false,
 *   @p closedir() shall return the result of @p{__libc_result()} for @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_DIRECTORY_CLOSEDIR_02}
 *
 * @design
 * 1. If @p{dirp->is_open} is true: @llrref{LLRQ_LIBC_DIRECTORY_CLOSEDIR_01}
 *    1. Set @p{dirp->is_open} to @p{false}.
 *    2. Set @p result to @p{close(dirp->fildes)}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_DIRECTORY_CLOSEDIR_02}
 *    1. Set @p result to @p{__libc_result(EBADF)}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_DIRECTORY_CLOSEDIR_01},
 *    @llrref{LLRQ_LIBC_DIRECTORY_CLOSEDIR_02}
 *
 * @calls
 * - close()
 * - `__libc_result()`
 */
int closedir(DIR *dirp)
{
    int result;

    if (dirp->is_open) {
        dirp->is_open = false;
        result = close(dirp->fildes);
    } else {
        result = __libc_result(EBADF);
    }

    return result;
}
