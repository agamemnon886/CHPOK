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

// stat() of libc.

/**
 * @file
 * stat().
 */

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname missing
 *
 * @description
 * Gives the error number for a path that names no shared memory object: the
 * part before its second slash may name one, which is no directory.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path, which begins with a slash.}
 * @endtable
 *
 * @return ENOTDIR if an object has the name of this part, else ENOENT.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, char[], The name of the memory block of the object}
 * @row{error, int, The error number}
 * @row{length, const size_t, The length of the part, without its slash}
 * @row{status, jet_shm_status_t, What the kernel tells about the object, not
 *   used}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_MISSING_01}: If @p path has a second slash, and what
 *   is before it is the name of a shared memory object to which the partition
 *   has access, @p missing() shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_LIBC_FILE_004}
 *   @traces_to{LLRQ_LIBC_STAT_MISSING_01}
 * - @hlrid{HLRQ_LIBC_STAT_MISSING_02}: If @p path has no second slash, or what
 *   is before it is not such a name, @p missing() shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_004}
 *   @traces_to{LLRQ_LIBC_STAT_MISSING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_MISSING_01}: If @p path has a second slash at most
 *   @p{MAX_NAME_LENGTH} characters behind the first one, and
 *   @p jet_shm_get_status() returns 0 for the characters between them, with
 *   zeros behind them, @p missing() shall return @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_STAT_MISSING_01}
 * - @llrid{LLRQ_LIBC_STAT_MISSING_02}: If @p path has no second slash, or more
 *   than @p{MAX_NAME_LENGTH} characters between both, or
 *   @p jet_shm_get_status() does not return 0 for these characters,
 *   @p missing() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_LIBC_STAT_MISSING_02}
 *
 * @design
 * 1. Set @p length to @p{strcspn(&path[1], "/")}.
 *    @llrref{LLRQ_LIBC_STAT_MISSING_01}, @llrref{LLRQ_LIBC_STAT_MISSING_02}
 * 2. Set @p block to @p{""}. @llrref{LLRQ_LIBC_STAT_MISSING_01}
 * 3. Set @p error to @p{ENOENT}. @llrref{LLRQ_LIBC_STAT_MISSING_02}
 * 4. If @p{path[length + 1U]} is equal to @p{'/'} and @p length is less than or
 *    equal to @p{(size_t) MAX_NAME_LENGTH}: @llrref{LLRQ_LIBC_STAT_MISSING_01},
 *    @llrref{LLRQ_LIBC_STAT_MISSING_02}
 *    1. Call @p memcpy() with the arguments @p block, the address of
 *       @p{path[1]} and @p length, and discard the result.
 *       @llrref{LLRQ_LIBC_STAT_MISSING_01}
 *    2. If @p{jet_shm_get_status(block, &status)} is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_STAT_MISSING_01}
 *       1. Set @p error to @p{ENOTDIR}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_STAT_MISSING_01},
 *    @llrref{LLRQ_LIBC_STAT_MISSING_02}
 *
 * @calls
 * - strcspn()
 * - memcpy()
 * - jet_shm_get_status()
 */
static int missing(const char *path)
{
    const size_t length = strcspn(&path[1], "/");
    char block[MAX_NAME_LENGTH] = "";
    jet_shm_status_t status;
    int error = ENOENT;

    if ((path[length + 1U] == '/') && (length <= (size_t) MAX_NAME_LENGTH)) {
        (void) memcpy(block, &path[1], length);
        if (jet_shm_get_status(block, &status) == 0) {
            error = ENOTDIR;
        }
    }

    return error;
}

/**
 * @funcname stat
 *
 * @description
 * Tells about a file (POSIX). The profile has no files yet but the shared
 * memory objects: their names are paths for this function.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @row{buf, struct stat *, [out] What is known about it.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno: ENAMETOOLONG, ENOENT or
 *         ENOTDIR.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, char[], The name of the memory block of the object}
 * @row{error, int, The error number, or 0}
 * @row{status, jet_shm_status_t, What the kernel tells about the object}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STAT_STAT_01}: If @p path is the name of a shared memory
 *   object that exists, and the partition has access to its memory block,
 *   @p stat() shall store at @p buf its type, its permissions, its size, a
 *   number of its own, 1 name, and 0 for its device, its user, its group and
 *   its times, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_004}
 *   @traces_to{LLRQ_LIBC_STAT_STAT_01}
 * - @hlrid{HLRQ_LIBC_STAT_STAT_02}: If @p path has 256 characters or more,
 *   @p stat() shall set @p errno to @p{ENAMETOOLONG} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STAT_STAT_02}
 * - @hlrid{HLRQ_LIBC_STAT_STAT_03}: If @p path names no object, @p stat() shall
 *   set @p errno to @p{ENOENT} and return -1, also for an empty path and for
 *   one that does not begin with a slash.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STAT_STAT_03, LLRQ_LIBC_STAT_STAT_04}
 * - @hlrid{HLRQ_LIBC_STAT_STAT_04}: If @p path has a slash behind the name of
 *   an object, @p stat() shall set @p errno to @p{ENOTDIR} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STAT_STAT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STAT_STAT_01}: If @p{__libc_shm_name()} returns 0 for
 *   @p path and @p jet_shm_get_status() returns 0 for the name of the block,
 *   @p stat() shall set @p st_ino at @p buf to the @p id of the status plus 1,
 *   @p st_mode to @p{__S_IFSHM} and the @p mode of the status, @p st_nlink to
 *   1, @p st_size to the @p size of the status and all other members to 0, and
 *   return the result of @p{__libc_result()} for 0.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_01}
 * - @llrid{LLRQ_LIBC_STAT_STAT_02}: If @p{__libc_shm_name()} returns another
 *   number than 0 and @p{EINVAL}, @p stat() shall return the result of
 *   @p{__libc_result()} for it.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_02}
 * - @llrid{LLRQ_LIBC_STAT_STAT_03}: If @p{__libc_shm_name()} returns
 *   @p{EINVAL}, @p stat() shall return the result of @p{__libc_result()} for
 *   @p{ENOENT}.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_03}
 * - @llrid{LLRQ_LIBC_STAT_STAT_04}: If @p{__libc_shm_name()} returns 0 and
 *   @p jet_shm_get_status() returns @p{ENOENT}, @p stat() shall return the
 *   result of @p{__libc_result()} for the result of @p missing() for @p{path}.
 *   @traced_from{HLRQ_LIBC_STAT_STAT_03, HLRQ_LIBC_STAT_STAT_04}
 *
 * @design
 * 1. Set @p error to @p{__libc_shm_name(path, block)}.
 *    @llrref{LLRQ_LIBC_STAT_STAT_01}, @llrref{LLRQ_LIBC_STAT_STAT_02},
 *    @llrref{LLRQ_LIBC_STAT_STAT_03}
 * 2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_STAT_STAT_01},
 *    @llrref{LLRQ_LIBC_STAT_STAT_04}
 *    1. Set @p error to @p{jet_shm_get_status(block, &status)}.
 *    2. If @p error is equal to @p{ENOENT}: @llrref{LLRQ_LIBC_STAT_STAT_04}
 *       1. Set @p error to @p{missing(path)}.
 * 3. Otherwise, if @p error is equal to @p{EINVAL}:
 *    @llrref{LLRQ_LIBC_STAT_STAT_03}
 *    1. Set @p error to @p{ENOENT}.
 * 4. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_STAT_STAT_01}
 *    1. Call @p memset() with the arguments @p buf, @p 0 and @p{sizeof(*buf)},
 *       and discard the result.
 *    2. Set @p{buf->st_ino} to @p{(ino_t) status.id + 1U}.
 *    3. Set @p{buf->st_mode} to @p{(mode_t) __S_IFSHM | (mode_t) status.mode}.
 *    4. Set @p{buf->st_nlink} to @p{1U}.
 *    5. Set @p{buf->st_size} to @p{(off_t) status.size}.
 * 5. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_STAT_STAT_01},
 *    @llrref{LLRQ_LIBC_STAT_STAT_02}, @llrref{LLRQ_LIBC_STAT_STAT_03},
 *    @llrref{LLRQ_LIBC_STAT_STAT_04}
 *
 * @calls
 * - `__libc_shm_name()`
 * - jet_shm_get_status()
 * - missing()
 * - memset()
 * - `__libc_result()`
 */
int stat(const char *path, struct stat *buf)
{
    char block[MAX_NAME_LENGTH];
    jet_shm_status_t status;
    int error = __libc_shm_name(path, block);

    if (error == 0) {
        error = jet_shm_get_status(block, &status);
        if (error == ENOENT) {
            error = missing(path);
        }
    } else if (error == EINVAL) {
        // There is no directory in which a name without a slash could be.
        error = ENOENT;
    } else {
        // The name is too long.
    }
    if (error == 0) {
        (void) memset(buf, 0, sizeof(*buf));
        buf->st_ino = (ino_t) status.id + 1U;
        buf->st_mode = (mode_t) __S_IFSHM | (mode_t) status.mode;
        buf->st_nlink = 1U;
        buf->st_size = (off_t) status.size;
    }

    return __libc_result(error);
}
