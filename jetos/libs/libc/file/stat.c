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
 * Modified by Kirill Brazhnikov, 2027-01-02: files and directories, and
 * fstat().
 */

// stat() and fstat() of libc.

/**
 * @file
 * stat() and fstat().
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <core/syscall.h>
#include <uapi/types.h>
#include "../pthread/pthread_internal.h"
#include "../time/time_internal.h"
#include "file_internal.h"

/**
 * @funcname tell_file
 *
 * @description
 * Makes what stat() tells about a file of what the kernel tells about it.
 *
 * @params
 * @table
 * @row{device, dev_t, [in] The device on which the file is.}
 * @row{status, const jet_file_status_t *, [in] What the kernel tells.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{type, mode_t, The type of the file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_TELL_FILE_01}: @p tell_file() shall store at @p buf
 *   the device, the number, the type, the permissions, the number of names, the
 *   size and the three times of the file, and 0 for its user and its group.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_FILE_01, LLRQ_LIBC_STAT_TELL_FILE_02,
 *     LLRQ_LIBC_STAT_TELL_FILE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_TELL_FILE_01}: @p tell_file() shall set @p st_dev at
 *   @p buf to @p{device}, @p st_ino to @p file of @p status plus
 *   @p{INODE_FIRST}, @p st_nlink to its @p{links}, @p st_size to its @p{size},
 *   and all members that no requirement names to 0.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_FILE_01}
 * - @llrid{LLRQ_LIBC_STAT_TELL_FILE_02}: @p tell_file() shall set @p st_mode at
 *   @p buf to the @p mode of @p status with @p{S_IFDIR} if its @p kind is
 *   @p{JET_FILE_DIRECTORY}, and with @p{S_IFREG} if it is not.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_FILE_01}
 * - @llrid{LLRQ_LIBC_STAT_TELL_FILE_03}: @p tell_file() shall call
 *   @p{__libc_time_split()} once for each of @p{accessed}, @p modified and
 *   @p changed of @p{status}, with the address of @p{st_atim}, @p st_mtim and
 *   @p st_ctim at @p{buf}.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_FILE_01}
 *
 * @design
 * 1. Set @p type to @p{S_IFREG}. @llrref{LLRQ_LIBC_STAT_TELL_FILE_02}
 * 2. If @p{status->kind} is equal to @p{JET_FILE_DIRECTORY}:
 *    @llrref{LLRQ_LIBC_STAT_TELL_FILE_02}
 *    1. Set @p type to @p{S_IFDIR}.
 * 3. Call @p memset() with the arguments @p buf, @p 0 and @p{sizeof(*buf)}, and
 *    discard the result. @llrref{LLRQ_LIBC_STAT_TELL_FILE_01}
 * 4. Set @p{buf->st_dev} to @p device. @llrref{LLRQ_LIBC_STAT_TELL_FILE_01}
 * 5. Set @p{buf->st_ino} to @p{(ino_t) status->file + INODE_FIRST}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_FILE_01}
 * 6. Set @p{buf->st_mode} to @p{type | (mode_t) status->mode}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_FILE_02}
 * 7. Set @p{buf->st_nlink} to @p{(nlink_t) status->links}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_FILE_01}
 * 8. Set @p{buf->st_size} to @p{(off_t) status->size}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_FILE_01}
 * 9. Call @p{__libc_time_split()} with the arguments @p{status->accessed} and
 *    the address of @p{buf->st_atim}. @llrref{LLRQ_LIBC_STAT_TELL_FILE_03}
 * 10. Call @p{__libc_time_split()} with the arguments @p{status->modified} and
 *     the address of @p{buf->st_mtim}. @llrref{LLRQ_LIBC_STAT_TELL_FILE_03}
 * 11. Call @p{__libc_time_split()} with the arguments @p{status->changed} and
 *     the address of @p{buf->st_ctim}. @llrref{LLRQ_LIBC_STAT_TELL_FILE_03}
 *
 * @calls
 * - memset()
 * - `__libc_time_split()`
 */
static void tell_file(dev_t device, const jet_file_status_t *status,
                      struct stat *buf)
{
    mode_t type = S_IFREG;

    if (status->kind == JET_FILE_DIRECTORY) {
        type = S_IFDIR;
    }
    (void) memset(buf, 0, sizeof(*buf));
    buf->st_dev = device;
    buf->st_ino = (ino_t) status->file + INODE_FIRST;
    buf->st_mode = type | (mode_t) status->mode;
    buf->st_nlink = (nlink_t) status->links;
    buf->st_size = (off_t) status->size;
    __libc_time_split(status->accessed, &buf->st_atim);
    __libc_time_split(status->modified, &buf->st_mtim);
    __libc_time_split(status->changed, &buf->st_ctim);
}

/**
 * @funcname tell_root
 *
 * @description
 * Makes what stat() tells about the root directory. It is on no volume: the
 * library makes it, and no partition can change it. Its times aren't known.
 *
 * @params
 * @table
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, const jet_file_status_t, The status of a directory with one
 *   name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_TELL_ROOT_01}: @p tell_root() shall store at @p buf
 *   that the root directory is a directory that everybody may read and search
 *   in, but nobody may change, with one name and a number of its own.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_015, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_ROOT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_TELL_ROOT_01}: @p tell_root() shall call
 *   @p tell_file() once with @p{DEVICE_ROOT}, a status with the @p kind
 *   @p{JET_FILE_DIRECTORY}, the @p mode @p{FILE_ROOT_MODE}, 1 in @p links and 0
 *   in all other members, and @p{buf}.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_ROOT_01}
 *
 * @design
 * 1. Set @p status to a status with the @p kind @p{JET_FILE_DIRECTORY}, the
 *    @p mode @p{FILE_ROOT_MODE}, @p links @p{1U} and 0 in all other members.
 *    @llrref{LLRQ_LIBC_STAT_TELL_ROOT_01}
 * 2. Call @p tell_file() with the arguments @p{DEVICE_ROOT}, the address of
 *    @p status and @p{buf}. @llrref{LLRQ_LIBC_STAT_TELL_ROOT_01}
 *
 * @calls
 * - tell_file()
 */
static void tell_root(struct stat *buf)
{
    const jet_file_status_t status = {
        .kind = JET_FILE_DIRECTORY, .mode = FILE_ROOT_MODE, .links = 1U
    };

    tell_file(DEVICE_ROOT, &status, buf);
}

/**
 * @funcname tell_object
 *
 * @description
 * Makes what stat() tells about a shared memory object of what the kernel tells
 * about it.
 *
 * @params
 * @table
 * @row{status, const jet_shm_status_t *, [in] What the kernel tells.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_TELL_OBJECT_01}: @p tell_object() shall store at
 *   @p buf the type, the permissions, the size and the number of the object, 1
 *   name, and 0 for its device, its user, its group and its times.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_TELL_OBJECT_01}: @p tell_object() shall set @p st_dev
 *   at @p buf to @p{DEVICE_SHM}, @p st_ino to the @p id of @p status plus
 *   @p{INODE_FIRST}, @p st_mode to @p{__S_IFSHM} and its @p{mode}, @p st_nlink
 *   to 1, @p st_size to its @p{size}, and all other members to 0.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_OBJECT_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p buf, @p 0 and @p{sizeof(*buf)}, and
 *    discard the result. @llrref{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 * 2. Set @p{buf->st_dev} to @p{DEVICE_SHM}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 * 3. Set @p{buf->st_ino} to @p{(ino_t) status->id + INODE_FIRST}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 * 4. Set @p{buf->st_mode} to @p{(mode_t) __S_IFSHM | (mode_t) status->mode}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 * 5. Set @p{buf->st_nlink} to @p{1U}. @llrref{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 * 6. Set @p{buf->st_size} to @p{(off_t) status->size}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_OBJECT_01}
 *
 * @calls
 * - memset()
 */
static void tell_object(const jet_shm_status_t *status, struct stat *buf)
{
    (void) memset(buf, 0, sizeof(*buf));
    buf->st_dev = DEVICE_SHM;
    buf->st_ino = (ino_t) status->id + INODE_FIRST;
    buf->st_mode = (mode_t) __S_IFSHM | (mode_t) status->mode;
    buf->st_nlink = 1U;
    buf->st_size = (off_t) status->size;
}

/**
 * @funcname find_object
 *
 * @description
 * Finds a shared memory object by its path: for stat() and access(), it is a
 * file in the root directory. The configuration allows no volume with the same
 * name.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] Where the path leads to, but not the
 *   root directory. It gets may_write.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @return 0; ENOENT if there is no such object; ENOTDIR if the path goes on
 *         behind it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{name, const char *, The path behind its first slash}
 * @row{length, const size_t, The length of the first name of the path}
 * @row{block, char[], This name, as that of a memory block}
 * @row{status, jet_shm_status_t, What the kernel tells about the object}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_FIND_OBJECT_01}: If the path is the name of a shared
 *   memory object that exists, and the partition has access to its memory
 *   block, @p find_object() shall store what is known about it at @p{buf}, and
 *   at @p place whether the partition may write to it, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_016}
 *   @traces_to{LLRQ_LIBC_STAT_FIND_OBJECT_01}
 * - @hlrid{HLRQ_LIBC_STAT_FIND_OBJECT_02}: If there is no such object,
 *   @p find_object() shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_016}
 *   @traces_to{LLRQ_LIBC_STAT_FIND_OBJECT_02, LLRQ_LIBC_STAT_FIND_OBJECT_03}
 * - @hlrid{HLRQ_LIBC_STAT_FIND_OBJECT_03}: If the path goes on behind the name
 *   of such an object, @p find_object() shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_STAT_FIND_OBJECT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_FIND_OBJECT_01}: If the first name of the path has at
 *   most @p{MAX_NAME_LENGTH} characters, @p jet_shm_get_status() returns 0 for
 *   it with zeros behind it, and it is the only one, @p find_object() shall set
 *   @p may_write at @p place to whether that of the status is not 0, call
 *   @p tell_object() once with the status and @p buf and return 0.
 *   @traced_from{HLRQ_LIBC_STAT_FIND_OBJECT_01}
 * - @llrid{LLRQ_LIBC_STAT_FIND_OBJECT_02}: If the first name has more than
 *   @p{MAX_NAME_LENGTH} characters, @p find_object() shall return @p{ENOENT}
 *   without a system call.
 *   @traced_from{HLRQ_LIBC_STAT_FIND_OBJECT_02}
 * - @llrid{LLRQ_LIBC_STAT_FIND_OBJECT_03}: If @p jet_shm_get_status() does not
 *   return 0, @p find_object() shall return its result.
 *   @traced_from{HLRQ_LIBC_STAT_FIND_OBJECT_02}
 * - @llrid{LLRQ_LIBC_STAT_FIND_OBJECT_04}: If @p jet_shm_get_status() returns
 *   0, and there is a slash behind the name, @p find_object() shall return
 *   @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_STAT_FIND_OBJECT_03}
 *
 * @design
 * 1. Set @p name to the address of @p{place->path[1]}.
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01}
 * 2. Set @p length to @p{strcspn(name, "/")}.
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01}
 * 3. Set @p block to @p{""}. @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01}
 * 4. Set @p error to @p{ENOENT}. @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_02}
 * 5. If @p length is less than or equal to @p{(size_t) MAX_NAME_LENGTH}:
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01},
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_03}
 *    1. Call @p memcpy() with the arguments @p block, @p name and @p{length},
 *       and discard the result. @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01}
 *    2. Call @p jet_shm_get_status() with the arguments @p block and the
 *       address of @p status, and store the result in @p error.
 *       @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01},
 *       @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_03}
 * 6. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01},
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_04}
 *    1. If @p{name[length]} is equal to @p{'/'}:
 *       @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_04}
 *       1. Set @p error to @p{ENOTDIR}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01}
 *       1. Set @p{place->may_write} to whether @p{status.may_write} is not
 *          equal to @p{0U}.
 *       2. Call @p tell_object() with the address of @p status and @p{buf}.
 * 7. Return @p error. @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_01},
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_02},
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_03},
 *    @llrref{LLRQ_LIBC_STAT_FIND_OBJECT_04}
 *
 * @calls
 * - strcspn()
 * - memcpy()
 * - jet_shm_get_status()
 * - tell_object()
 */
static int find_object(__libc_path_t *place, struct stat *buf)
{
    const char *name = &place->path[1];
    const size_t length = strcspn(name, "/");
    char block[MAX_NAME_LENGTH] = "";
    jet_shm_status_t status;
    int error = ENOENT;

    if (length <= (size_t) MAX_NAME_LENGTH) {
        (void) memcpy(block, name, length);
        error = jet_shm_get_status(block, &status);
    }
    if (error != 0) {
        // There is no such object.
    } else if (name[length] == '/') {
        error = ENOTDIR;
    } else {
        place->may_write = status.may_write != 0U;
        tell_object(&status, buf);
    }

    return error;
}

/**
 * @funcname __libc_path_find
 *
 * @description
 * Tells what is there where a path leads to: the root directory, a file or a
 * directory on a volume, or a shared memory object.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] Where the path leads to. The search
 *   notes the volume in it.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @return 0; ENOTDIR if the path ends with a slash and there is no directory;
 *         an error number of the kernel or of find_object().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{status, jet_file_status_t, What the kernel tells about the file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT___LIBC_PATH_FIND_01}: If the path leads to something
 *   that is there, and that is a directory if the path ends with a slash,
 *   @p{__libc_path_find()} shall store what is known about it at @p buf and
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_016, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_STAT___LIBC_PATH_FIND_01,
 *     LLRQ_LIBC_STAT___LIBC_PATH_FIND_02, LLRQ_LIBC_STAT___LIBC_PATH_FIND_04}
 * - @hlrid{HLRQ_LIBC_STAT___LIBC_PATH_FIND_02}: If the path leads to something
 *   else than a directory and ends with a slash, @p{__libc_path_find()} shall
 *   return @p{ENOTDIR}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_STAT___LIBC_PATH_FIND_05}
 * - @hlrid{HLRQ_LIBC_STAT___LIBC_PATH_FIND_03}: If there is nothing, or the
 *   partition may not search in a directory of the path, @p{__libc_path_find()}
 *   shall return the error number for it.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_STAT___LIBC_PATH_FIND_03,
 *     LLRQ_LIBC_STAT___LIBC_PATH_FIND_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT___LIBC_PATH_FIND_01}: If @p path at @p place is
 *   empty, @p{__libc_path_find()} shall call @p tell_root() once with @p{buf}.
 *   @traced_from{HLRQ_LIBC_STAT___LIBC_PATH_FIND_01}
 * - @llrid{LLRQ_LIBC_STAT___LIBC_PATH_FIND_02}: If @p path is not empty,
 *   @p{__libc_path_locate()} returns true for @p{place}, and the result of
 *   @p jet_file_find() for @p file at @p place is 0, @p{__libc_path_find()}
 *   shall call @p tell_file() once with the number of the volume plus
 *   @p{DEVICE_VOLUMES}, the status and @p{buf}.
 *   @traced_from{HLRQ_LIBC_STAT___LIBC_PATH_FIND_01}
 * - @llrid{LLRQ_LIBC_STAT___LIBC_PATH_FIND_03}: If the result of
 *   @p jet_file_find() is not 0, @p{__libc_path_find()} shall return the result
 *   of @p{__libc_file_error()} for it.
 *   @traced_from{HLRQ_LIBC_STAT___LIBC_PATH_FIND_03}
 * - @llrid{LLRQ_LIBC_STAT___LIBC_PATH_FIND_04}: If @p{__libc_path_locate()}
 *   returns false, @p{__libc_path_find()} shall call @p find_object() once with
 *   @p place and @p{buf}, and return its result if it is not 0.
 *   @traced_from{HLRQ_LIBC_STAT___LIBC_PATH_FIND_01,
 *     HLRQ_LIBC_STAT___LIBC_PATH_FIND_03}
 * - @llrid{LLRQ_LIBC_STAT___LIBC_PATH_FIND_05}: If all this has given no error,
 *   @p end at @p place is @p{PATH_ENDS_SLASH}, and the mode at @p buf is not
 *   that of a directory, @p{__libc_path_find()} shall return @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_STAT___LIBC_PATH_FIND_02}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_01},
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_02}
 * 2. If @p{place->path[0]} is equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_01}
 *    1. Call @p tell_root() with the argument @p{buf}.
 * 3. Otherwise, if @p{__libc_path_locate(place)} is true:
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_02},
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_03}
 *    1. Call @p jet_file_find() with the addresses of @p{place->file} and
 *       @p{status}, and @p{__libc_file_error()} with its result, and store the
 *       result in @p error. @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_02},
 *       @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_03}
 *    2. If @p error is equal to @p 0:
 *       @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_02}
 *       1. Call @p tell_file() with the arguments
 *          @p{DEVICE_VOLUMES + place->file.volume}, the address of @p status
 *          and @p{buf}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_04}
 *    1. Set @p error to @p{find_object(place, buf)}.
 * 5. If @p error is equal to @p 0, @p{place->end} is equal to
 *    @p{PATH_ENDS_SLASH} and @p{S_ISDIR(buf->st_mode)} is false:
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_05}
 *    1. Set @p error to @p{ENOTDIR}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_01},
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_02},
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_03},
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_04},
 *    @llrref{LLRQ_LIBC_STAT___LIBC_PATH_FIND_05}
 *
 * @calls
 * - tell_root()
 * - `__libc_path_locate()`
 * - `__libc_file_error()`
 * - jet_file_find()
 * - tell_file()
 * - find_object()
 */
int __libc_path_find(__libc_path_t *place, struct stat *buf)
{
    int error = 0;

    if (place->path[0] == '\0') {
        tell_root(buf);
    } else if (__libc_path_locate(place)) {
        jet_file_status_t status;

        error = __libc_file_error(jet_file_find(&place->file, &status));
        if (error == 0) {
            tell_file(DEVICE_VOLUMES + place->file.volume, &status, buf);
        }
    } else {
        error = find_object(place, buf);
    }
    if ((error == 0) && (place->end == PATH_ENDS_SLASH) &&
        !S_ISDIR(buf->st_mode)) {
        error = ENOTDIR;
    }

    return error;
}

/**
 * @funcname stat
 *
 * @description
 * Tells about a file (POSIX): a file or a directory on a volume, the root
 * directory, or a shared memory object, whose name is a path for this function.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_STAT_01}: If @p path leads to a file, a directory or
 *   a shared memory object, @p stat() shall store what is known about it at
 *   @p buf and return 0.
 *   @traced_from{SRQ_LIBC_FILE_004}
 *   @traces_to{LLRQ_LIBC_STAT_STAT_01}
 * - @hlrid{HLRQ_LIBC_STAT_STAT_02}: If it leads to nothing, or cannot be
 *   followed, @p stat() shall set @p errno to the error number for it and
 *   return -1.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STAT_STAT_02, LLRQ_LIBC_STAT_STAT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_STAT_01}: If @p{__libc_path_resolve()} returns 0 for
 *   @p{path}, and @p{__libc_path_find()} returns 0 for the result and @p{buf},
 *   @p stat() shall return the result of @p{__libc_result()} for 0.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_01}
 * - @llrid{LLRQ_LIBC_STAT_STAT_02}: If @p{__libc_path_resolve()} does not
 *   return 0, @p stat() shall return the result of @p{__libc_result()} for its
 *   result without calling @p{__libc_path_find()}.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_02}
 * - @llrid{LLRQ_LIBC_STAT_STAT_03}: If @p{__libc_path_resolve()} returns 0, and
 *   @p{__libc_path_find()} does not, @p stat() shall return the result of
 *   @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_02}
 *
 * @design
 * 1. Call @p{__libc_path_resolve()} with the arguments @p path and the address
 *    of @p place, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_STAT_STAT_01}, @llrref{LLRQ_LIBC_STAT_STAT_02}
 * 2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_STAT_STAT_01},
 *    @llrref{LLRQ_LIBC_STAT_STAT_03}
 *    1. Set @p error to @p{__libc_path_find(&place, buf)}.
 * 3. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_STAT_STAT_01},
 *    @llrref{LLRQ_LIBC_STAT_STAT_02}, @llrref{LLRQ_LIBC_STAT_STAT_03}
 *
 * @calls
 * - `__libc_path_resolve()`
 * - `__libc_path_find()`
 * - `__libc_result()`
 */
int stat(const char *path, struct stat *buf)
{
    __libc_path_t place;
    int error = __libc_path_resolve(path, &place);

    if (error == 0) {
        error = __libc_path_find(&place, buf);
    }

    return __libc_result(error);
}

/**
 * @funcname tell_device
 *
 * @description
 * Makes what fstat() tells about the console or a socket.
 *
 * @params
 * @table
 * @row{type, mode_t, [in] The type of the file.}
 * @row{number, ino_t, [in] Its number on the device DEVICE_ROOT.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_TELL_DEVICE_01}: @p tell_device() shall store at
 *   @p buf the type and the number of the file, the permissions to read and
 *   write it, 1 name, a device that is that of no volume, and 0 for its user,
 *   its group, its size and its times.
 *   @traced_from{SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_DEVICE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_TELL_DEVICE_01}: @p tell_device() shall set @p st_dev
 *   at @p buf to @p{DEVICE_ROOT}, @p st_ino to @p{number}, @p st_mode to
 *   @p{type}, @p{S_IRUSR} and @p{S_IWUSR}, @p st_nlink to 1, and all other
 *   members to 0.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_DEVICE_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p buf, @p 0 and @p{sizeof(*buf)}, and
 *    discard the result. @llrref{LLRQ_LIBC_STAT_TELL_DEVICE_01}
 * 2. Set @p{buf->st_dev} to @p{DEVICE_ROOT}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_DEVICE_01}
 * 3. Set @p{buf->st_ino} to @p number. @llrref{LLRQ_LIBC_STAT_TELL_DEVICE_01}
 * 4. Set @p{buf->st_mode} to @p{type | S_IRUSR | S_IWUSR}.
 *    @llrref{LLRQ_LIBC_STAT_TELL_DEVICE_01}
 * 5. Set @p{buf->st_nlink} to @p{1U}. @llrref{LLRQ_LIBC_STAT_TELL_DEVICE_01}
 *
 * @calls
 * - memset()
 */
static void tell_device(mode_t type, ino_t number, struct stat *buf)
{
    (void) memset(buf, 0, sizeof(*buf));
    buf->st_dev = DEVICE_ROOT;
    buf->st_ino = number;
    buf->st_mode = type | S_IRUSR | S_IWUSR;
    buf->st_nlink = 1U;
}

/**
 * @funcname tell_other
 *
 * @description
 * Tells fstat() about a descriptor that refers to no file: the console, a
 * socket or a shared memory object.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @row{descriptor, const __libc_descriptor_t *, [in] What it refers to.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @return 0, or EBADF.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{status, jet_shm_status_t, What the kernel tells about the object}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_TELL_OTHER_01}: If @p descriptor is that of the
 *   console, @p tell_other() shall store at @p buf that it is a character
 *   device and return 0.
 *   @traced_from{SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_OTHER_01}
 * - @hlrid{HLRQ_LIBC_STAT_TELL_OTHER_02}: If it is that of a socket,
 *   @p tell_other() shall store at @p buf that it is a socket, with a number of
 *   its own, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_OTHER_02}
 * - @hlrid{HLRQ_LIBC_STAT_TELL_OTHER_03}: If it is that of a shared memory
 *   object, @p tell_other() shall store at @p buf what is known about the
 *   object and return 0.
 *   @traced_from{SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_OTHER_03}
 * - @hlrid{HLRQ_LIBC_STAT_TELL_OTHER_04}: If it is not open, or that of a
 *   message queue, @p tell_other() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_TELL_OTHER_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_TELL_OTHER_01}: If the @p type of @p descriptor is
 *   @p{DESCRIPTOR_STREAM}, @p tell_other() shall call @p tell_device() once
 *   with @p{S_IFCHR}, @p{INODE_CONSOLE} and @p{buf}, and return 0.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_OTHER_01}
 * - @llrid{LLRQ_LIBC_STAT_TELL_OTHER_02}: If the @p type is
 *   @p{DESCRIPTOR_SOCKET}, @p tell_other() shall call @p tell_device() once
 *   with @p{S_IFSOCK}, @p fildes plus @p{INODE_SOCKETS} and @p{buf}, and return
 *   0.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_OTHER_02}
 * - @llrid{LLRQ_LIBC_STAT_TELL_OTHER_03}: If the @p type is @p{DESCRIPTOR_SHM},
 *   @p tell_other() shall call @p jet_shm_look() once with the @p object of
 *   @p{descriptor}, then @p tell_object() once with the status and @p{buf}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_OTHER_03}
 * - @llrid{LLRQ_LIBC_STAT_TELL_OTHER_04}: If the @p type is none of these,
 *   @p tell_other() shall return @p{EBADF} without writing.
 *   @traced_from{HLRQ_LIBC_STAT_TELL_OTHER_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_STAT_TELL_OTHER_01},
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_02},
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_03}
 * 2. If @p{descriptor->type} is equal to @p{DESCRIPTOR_STREAM}:
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_01}
 *    1. Call @p tell_device() with the arguments @p{S_IFCHR}, @p{INODE_CONSOLE}
 *       and @p{buf}.
 * 3. Otherwise, if @p{descriptor->type} is equal to @p{DESCRIPTOR_SOCKET}:
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_02}
 *    1. Call @p tell_device() with the arguments @p{S_IFSOCK},
 *       @p{(ino_t) fildes + INODE_SOCKETS} and @p{buf}.
 * 4. Otherwise, if @p{descriptor->type} is equal to @p{DESCRIPTOR_SHM}:
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_03}
 *    1. Set @p status to a status with the @p id @p{descriptor->object} and 0
 *       in all other members.
 *    2. Call @p jet_shm_look() with the arguments @p{descriptor->object} and
 *       the address of @p status, and discard the result.
 *    3. Call @p tell_object() with the address of @p status and @p{buf}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_STAT_TELL_OTHER_04}
 *    1. Set @p error to @p{EBADF}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_STAT_TELL_OTHER_01},
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_02},
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_03},
 *    @llrref{LLRQ_LIBC_STAT_TELL_OTHER_04}
 *
 * @calls
 * - tell_device()
 * - jet_shm_look()
 * - tell_object()
 */
static int tell_other(int fildes, const __libc_descriptor_t *descriptor,
                      struct stat *buf)
{
    int error = 0;

    if (descriptor->type == DESCRIPTOR_STREAM) {
        tell_device(S_IFCHR, INODE_CONSOLE, buf);
    } else if (descriptor->type == DESCRIPTOR_SOCKET) {
        tell_device(S_IFSOCK, (ino_t) fildes + INODE_SOCKETS, buf);
    } else if (descriptor->type == DESCRIPTOR_SHM) {
        jet_shm_status_t status = { .id = descriptor->object };

        // Nobody can remove the object, so this doesn't fail.
        (void) jet_shm_look(descriptor->object, &status);
        tell_object(&status, buf);
    } else {
        error = EBADF;
    }

    return error;
}

/**
 * @funcname fstat
 *
 * @description
 * Tells about what a descriptor refers to (POSIX): an open file or directory,
 * the console, a socket or a shared memory object.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @return 0, or -1 with EBADF in errno.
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
 * @row{status, jet_file_status_t, What the kernel tells about the file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_FSTAT_01}: If @p fildes refers to a file, a
 *   directory, the console, a socket or a shared memory object, @p fstat()
 *   shall store what is known about it at @p buf and return 0.
 *   @traced_from{SRQ_LIBC_FILE_015}
 *   @traces_to{LLRQ_LIBC_STAT_FSTAT_01, LLRQ_LIBC_STAT_FSTAT_02,
 *     LLRQ_LIBC_STAT_FSTAT_03}
 * - @hlrid{HLRQ_LIBC_STAT_FSTAT_02}: If @p fildes is not open, or is that of a
 *   message queue, @p fstat() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STAT_FSTAT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_FSTAT_01}: If @p{__libc_file_begin()} does not return
 *   NULL for @p{fildes}, and the @p type of the descriptor is
 *   @p{DESCRIPTOR_ROOT}, @p fstat() shall call @p tell_root() once with
 *   @p{buf}, then @p{__libc_file_end()} once, and return the result of
 *   @p{__libc_result()} for 0.
 *   @traced_from{HLRQ_LIBC_STAT_FSTAT_01}
 * - @llrid{LLRQ_LIBC_STAT_FSTAT_02}: If @p{__libc_file_begin()} does not return
 *   NULL, and the @p type is not @p{DESCRIPTOR_ROOT}, @p fstat() shall call
 *   @p jet_file_get_status() once with the @p object of the descriptor, then
 *   @p tell_file() once with the @p device of the file, the status and @p{buf},
 *   then @p{__libc_file_end()} once, and return the result of
 *   @p{__libc_result()} for 0.
 *   @traced_from{HLRQ_LIBC_STAT_FSTAT_01}
 * - @llrid{LLRQ_LIBC_STAT_FSTAT_03}: If @p{__libc_file_begin()} returns NULL,
 *   @p fstat() shall return the result of @p{__libc_result()} for that of
 *   @p tell_other() for @p{fildes}, the descriptor and @p{buf}.
 *   @traced_from{HLRQ_LIBC_STAT_FSTAT_01, HLRQ_LIBC_STAT_FSTAT_02}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_STAT_FSTAT_01}, @llrref{LLRQ_LIBC_STAT_FSTAT_02},
 *    @llrref{LLRQ_LIBC_STAT_FSTAT_03}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_STAT_FSTAT_01},
 *    @llrref{LLRQ_LIBC_STAT_FSTAT_02}
 * 3. If @p file is NULL: @llrref{LLRQ_LIBC_STAT_FSTAT_03}
 *    1. Set @p error to @p{tell_other(fildes, &descriptor, buf)}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STAT_FSTAT_01},
 *    @llrref{LLRQ_LIBC_STAT_FSTAT_02}
 *    1. If @p{descriptor.type} is equal to @p{DESCRIPTOR_ROOT}:
 *       @llrref{LLRQ_LIBC_STAT_FSTAT_01}
 *       1. Call @p tell_root() with the argument @p{buf}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_STAT_FSTAT_02}
 *       1. Set @p status to a status with the @p kind @p{JET_FILE_NONE} and 0
 *          in all other members.
 *       2. Call @p jet_file_get_status() with the arguments
 *          @p{descriptor.object} and the address of @p status, and discard the
 *          result.
 *       3. Call @p tell_file() with the arguments @p{file->device}, the address
 *          of @p status and @p{buf}.
 *    3. Call @p{__libc_file_end()} with the argument @p{file}.
 * 5. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_STAT_FSTAT_01},
 *    @llrref{LLRQ_LIBC_STAT_FSTAT_02}, @llrref{LLRQ_LIBC_STAT_FSTAT_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - tell_other()
 * - tell_root()
 * - jet_file_get_status()
 * - tell_file()
 * - `__libc_file_end()`
 * - `__libc_result()`
 */
int fstat(int fildes, struct stat *buf)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    int error = 0;

    if (file == NULL) {
        error = tell_other(fildes, &descriptor, buf);
    } else {
        if (descriptor.type == DESCRIPTOR_ROOT) {
            tell_root(buf);
        } else {
            jet_file_status_t status = { .kind = JET_FILE_NONE };

            // The file is open, so this doesn't fail.
            (void) jet_file_get_status(descriptor.object, &status);
            tell_file(file->device, &status, buf);
        }
        __libc_file_end(file);
    }

    return __libc_result(error);
}
