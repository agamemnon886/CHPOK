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

// unlink(), rmdir() and remove() of libc.

/**
 * @file
 * unlink(), rmdir() and remove().
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>
#include <core/syscall.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname remove_file
 *
 * @description
 * Removes a name of a file, for unlink() and remove(). A file that has no name
 * any more is there until the last one who has it open closes it.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @endtable
 *
 * @return 0; EPERM for a directory; another error number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{errors, const __libc_path_errors_t, The error numbers for a path that
 *   leads into no volume}
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_FILE_01}: If @p path leads to a file on a
 *   volume that the partition may change, @p remove_file() shall remove this
 *   name of the file and return 0.
 *   @traced_from{SRQ_LIBC_FILE_019, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_FILE_01}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_FILE_02}: If it leads to a directory, or to
 *   the root directory, @p remove_file() shall return @p{EPERM}.
 *   @traced_from{SRQ_LIBC_FILE_019, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_FILE_02,
 *     LLRQ_LIBC_UNLINK_REMOVE_FILE_03, LLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_FILE_03}: If the path ends with a slash and
 *   leads to a file, @p remove_file() shall return @p{ENOTDIR}, and the file
 *   stays.
 *   @traced_from{SRQ_LIBC_FILE_019, SRQ_LIBC_FILE_020, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_FILE_03}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_FILE_04}: If the name cannot be removed for
 *   another reason, @p remove_file() shall return the error number for this
 *   reason.
 *   @traced_from{SRQ_LIBC_FILE_019, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_FILE_01,
 *     LLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_FILE_01}: If @p{__libc_path_take()} returns
 *   0 for @p path and the path ends with a name, @p remove_file() shall call
 *   @p jet_file_remove() once with the path in the volume and @p{FALSE}, and
 *   return the result of @p{__libc_path_error()} for its result if this is not
 *   @p{EISDIR}.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_FILE_01,
 *     HLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_FILE_02}: If @p jet_file_remove() returns
 *   @p{EISDIR}, @p remove_file() shall return @p{EPERM}.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_FILE_02}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_FILE_03}: If @p{__libc_path_take()} returns
 *   0 and the path ends with something else than a name, @p remove_file() shall
 *   return the result of @p{__libc_path_refuse()} for @p{EPERM} without calling
 *   @p{jet_file_remove()}.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_FILE_02,
 *     HLRQ_LIBC_UNLINK_REMOVE_FILE_03}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_FILE_04}: If @p{__libc_path_take()} does not
 *   return 0 with the errors @p{EPERM} for the root directory and @p{ENOENT}
 *   for a name in it, @p remove_file() shall return its result.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_FILE_02,
 *     HLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 *
 * @design
 * 1. Set @p errors to @p{{ .root = EPERM, .missing = ENOENT }}.
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 * 2. Call @p{__libc_path_take()} with the arguments @p path and the addresses
 *    of @p errors and @p{place}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_03},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_02},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_03}
 *    1. If @p{place.end} is not equal to @p{PATH_ENDS_NAME}:
 *       @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_03}
 *       1. Set @p error to @p{__libc_path_refuse(&place, EPERM)}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_01},
 *       @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_02}
 *       1. Set @p error to @p{jet_file_remove(&place.file, FALSE)}.
 *          @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_01}
 *       2. If @p error is equal to @p{EISDIR}:
 *          @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_02}
 *          1. Set @p error to @p{EPERM}.
 *       3. Set @p error to @p{__libc_path_error(&place, false, error)}.
 *          @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_01}
 * 4. Return @p error. @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_02},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_03},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_FILE_04}
 *
 * @calls
 * - `__libc_path_take()`
 * - `__libc_path_refuse()`
 * - jet_file_remove()
 * - `__libc_path_error()`
 */
static int remove_file(const char *path)
{
    const __libc_path_errors_t errors = { .root = EPERM, .missing = ENOENT };
    __libc_path_t place;
    int error = __libc_path_take(path, &errors, &place);

    if (error != 0) {
        // The path leads to no file on a volume.
    } else if (place.end != PATH_ENDS_NAME) {
        error = __libc_path_refuse(&place, EPERM);
    } else {
        error = jet_file_remove(&place.file, FALSE);
        if (error == EISDIR) {
            error = EPERM;
        }
        error = __libc_path_error(&place, false, error);
    }

    return error;
}

/**
 * @funcname remove_directory
 *
 * @description
 * Removes an empty directory, for rmdir() and remove(). The working directory
 * stays: it is in use, and the same path would lead to another directory later.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @endtable
 *
 * @return 0; EBUSY if the directory is in use; EINVAL if the path ends with a
 *         dot; another error number.
 *
 * @globals
 * @table
 * @row{__libc_change_section, msection_t, The critical section of what changes
 *   the volumes, and of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{errors, const __libc_path_errors_t, The error numbers for a path that
 *   leads into no volume}
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01}: If @p path leads to an empty
 *   directory on a volume that the partition may change, and it is not the
 *   working directory, @p remove_directory() shall remove it and return 0.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01,
 *     LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_05}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02}: If it leads to the working
 *   directory, to a directory in which this is, to a volume or to the root
 *   directory, @p remove_directory() shall return @p{EBUSY}.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01,
 *     LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02,
 *     LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03}: If the path ends with a dot,
 *   @p remove_directory() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}: If the directory cannot be
 *   removed for another reason, @p remove_directory() shall return the error
 *   number for this reason: @p{ENOTEMPTY} if it is not empty, and @p{ENOTDIR}
 *   for a file.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_FILE_020}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01,
 *     LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01}: If @p{__libc_path_take()}
 *   returns 0 for @p{path}, the path does not end with a dot, and
 *   @p{__libc_directory_is_in()} returns false for it, @p remove_directory()
 *   shall call @p jet_file_remove() once with the path in the volume and
 *   @p{TRUE}, and return the result of @p{__libc_path_error()} for its result.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01,
 *     HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02,
 *     HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02}: If
 *   @p{__libc_directory_is_in()} returns true, @p remove_directory() shall
 *   return @p{EBUSY} without calling @p{jet_file_remove()}.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03}: If @p{__libc_path_take()}
 *   returns 0, and @p end of the path is @p{PATH_ENDS_DOT},
 *   @p remove_directory() shall return @p{EINVAL} without another call.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}: If @p{__libc_path_take()}
 *   does not return 0 with the errors @p{EBUSY} for the root directory and
 *   @p{ENOENT} for a name in it, @p remove_directory() shall return its result.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02,
 *     HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_05}: @p remove_directory() shall
 *   call @p{__libc_directory_is_in()} and @p jet_file_remove() in one stay in
 *   the critical section @p{__libc_change_section}.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01}
 *
 * @design
 * 1. Set @p errors to @p{{ .root = EBUSY, .missing = ENOENT }}.
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 * 2. Call @p{__libc_path_take()} with the arguments @p path and the addresses
 *    of @p errors and @p{place}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 * 3. If @p error is equal to @p 0:
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_05}
 *    1. If @p{place.end} is equal to @p{PATH_ENDS_DOT}:
 *       @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03}
 *       1. Set @p error to @p{EINVAL}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01},
 *       @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02},
 *       @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_05}
 *       1. Call @p msection_enter() with the address of
 *          @p{__libc_change_section}.
 *          @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_05}
 *       2. If @p{__libc_directory_is_in(place.path)} is true:
 *          @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02}
 *          1. Set @p error to @p{EBUSY}.
 *       3. Otherwise: @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01}
 *          1. Set @p error to @p{jet_file_remove(&place.file, TRUE)}.
 *          2. Set @p error to @p{__libc_path_error(&place, false, error)}.
 *       4. Call @p msection_leave() with the address of
 *          @p{__libc_change_section}.
 *          @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_05}
 * 4. Return @p error. @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_02},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_03},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_DIRECTORY_04}
 *
 * @calls
 * - `__libc_path_take()`
 * - msection_enter()
 * - `__libc_directory_is_in()`
 * - jet_file_remove()
 * - `__libc_path_error()`
 * - msection_leave()
 */
static int remove_directory(const char *path)
{
    const __libc_path_errors_t errors = { .root = EBUSY, .missing = ENOENT };
    __libc_path_t place;
    int error = __libc_path_take(path, &errors, &place);

    if (error != 0) {
        // The path leads to no directory on a volume.
    } else if (place.end == PATH_ENDS_DOT) {
        error = EINVAL;
    } else {
        msection_enter(&__libc_change_section);
        if (__libc_directory_is_in(place.path)) {
            error = EBUSY;
        } else {
            error = jet_file_remove(&place.file, TRUE);
            error = __libc_path_error(&place, false, error);
        }
        msection_leave(&__libc_change_section);
    }

    return error;
}

/**
 * @funcname unlink
 *
 * @description
 * Removes a name of a file (POSIX). With its last name, the file is gone, but
 * who has it open can still use it. rmdir() removes directories.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the file.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_UNLINK_UNLINK_01}: If the file @p path is there, and the
 *   partition may remove this name, @p unlink() shall remove it and return 0.
 *   @traced_from{SRQ_LIBC_FILE_019}
 *   @traces_to{LLRQ_LIBC_UNLINK_UNLINK_01}
 * - @hlrid{HLRQ_LIBC_UNLINK_UNLINK_02}: If it cannot be removed, @p unlink()
 *   shall set @p errno to the error number for the reason and return -1:
 *   @p{EPERM} for a directory.
 *   @traced_from{SRQ_LIBC_FILE_019, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_UNLINK_UNLINK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UNLINK_UNLINK_01}: @p unlink() shall return the result of
 *   @p{__libc_result()} for that of @p remove_file() for @p{path}.
 *   @traced_from{HLRQ_LIBC_UNLINK_UNLINK_01, HLRQ_LIBC_UNLINK_UNLINK_02}
 *
 * @design
 * 1. Return @p{__libc_result(remove_file(path))}.
 *    @llrref{LLRQ_LIBC_UNLINK_UNLINK_01}
 *
 * @calls
 * - `__libc_result()`
 * - remove_file()
 */
int unlink(const char *path)
{
    return __libc_result(remove_file(path));
}

/**
 * @funcname rmdir
 *
 * @description
 * Removes an empty directory (POSIX). Who has it open finds no names in it any
 * more.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the directory.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_UNLINK_RMDIR_01}: If @p path leads to an empty directory
 *   that the partition may remove, @p rmdir() shall remove it and return 0.
 *   @traced_from{SRQ_LIBC_FILE_018}
 *   @traces_to{LLRQ_LIBC_UNLINK_RMDIR_01}
 * - @hlrid{HLRQ_LIBC_UNLINK_RMDIR_02}: If it cannot be removed, @p rmdir()
 *   shall set @p errno to the error number for the reason and return -1:
 *   @p{ENOTEMPTY} if it is not empty, and @p{EBUSY} if it is in use.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_UNLINK_RMDIR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UNLINK_RMDIR_01}: @p rmdir() shall return the result of
 *   @p{__libc_result()} for that of @p remove_directory() for @p{path}.
 *   @traced_from{HLRQ_LIBC_UNLINK_RMDIR_01, HLRQ_LIBC_UNLINK_RMDIR_02}
 *
 * @design
 * 1. Return @p{__libc_result(remove_directory(path))}.
 *    @llrref{LLRQ_LIBC_UNLINK_RMDIR_01}
 *
 * @calls
 * - `__libc_result()`
 * - remove_directory()
 */
int rmdir(const char *path)
{
    return __libc_result(remove_directory(path));
}

/**
 * @funcname remove
 *
 * @description
 * Removes a name of a file as unlink() does, or a directory as rmdir() does (C,
 * POSIX).
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the file or the directory.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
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
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_01}: If @p path leads to a file, @p remove()
 *   shall do and return the same as @p{unlink()}.
 *   @traced_from{SRQ_LIBC_FILE_020, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_01}
 * - @hlrid{HLRQ_LIBC_UNLINK_REMOVE_02}: If it leads to a directory, @p remove()
 *   shall do and return the same as @p{rmdir()}.
 *   @traced_from{SRQ_LIBC_FILE_020, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_UNLINK_REMOVE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_01}: If the result of @p remove_file() for
 *   @p path is not @p{EPERM}, @p remove() shall return the result of
 *   @p{__libc_result()} for it.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_01}
 * - @llrid{LLRQ_LIBC_UNLINK_REMOVE_02}: If the result of @p remove_file() is
 *   @p{EPERM}, @p remove() shall return the result of @p{__libc_result()} for
 *   that of @p remove_directory() for @p{path}.
 *   @traced_from{HLRQ_LIBC_UNLINK_REMOVE_02}
 *
 * @design
 * 1. Set @p error to @p{remove_file(path)}. @llrref{LLRQ_LIBC_UNLINK_REMOVE_01}
 * 2. If @p error is equal to @p{EPERM}: @llrref{LLRQ_LIBC_UNLINK_REMOVE_02}
 *    1. Set @p error to @p{remove_directory(path)}.
 * 3. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_UNLINK_REMOVE_01},
 *    @llrref{LLRQ_LIBC_UNLINK_REMOVE_02}
 *
 * @calls
 * - remove_file()
 * - remove_directory()
 * - `__libc_result()`
 */
/*
	MISRA C:2025 Rule 21.6 deviation: this file implements remove() of libc.
*/
int remove(const char *path)
{
    int error = remove_file(path);

    if (error == EPERM) {
        // It is a directory.
        error = remove_directory(path);
    }

    return __libc_result(error);
}
