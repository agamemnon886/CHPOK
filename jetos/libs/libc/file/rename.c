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

// rename() of libc.

/**
 * @file
 * rename().
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <core/syscall.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname take_path
 *
 * @description
 * Takes one of the two paths of rename(). One that ends with a slash has to be
 * that of a directory that is there. One that ends with dots is refused.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @row{missing, int, [in] The error number for a name in the root directory
 *   that no volume has.}
 * @row{place, __libc_path_t *, [out] Where the path leads to.}
 * @endtable
 *
 * @return 0, or the error number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{errors, const __libc_path_errors_t, The error numbers for a path that
 *   leads into no volume}
 * @row{status, struct stat, What is there}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RENAME_TAKE_PATH_01}: If @p path leads into a volume and
 *   ends with a name, @p take_path() shall store where it leads to at @p place
 *   and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_TAKE_PATH_01}
 * - @hlrid{HLRQ_LIBC_RENAME_TAKE_PATH_02}: If @p path ends with a slash behind
 *   the name of a directory that is there, @p take_path() shall store where it
 *   leads to at @p place and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_RENAME_TAKE_PATH_02}
 * - @hlrid{HLRQ_LIBC_RENAME_TAKE_PATH_03}: If @p path ends with a slash, and
 *   there is no directory, @p take_path() shall return the error number for it.
 *   @traced_from{SRQ_LIBC_FILE_022, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_RENAME_TAKE_PATH_02}
 * - @hlrid{HLRQ_LIBC_RENAME_TAKE_PATH_04}: If @p path ends with one dot or two
 *   dots, @p take_path() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_TAKE_PATH_03}
 * - @hlrid{HLRQ_LIBC_RENAME_TAKE_PATH_05}: If @p path leads to the root
 *   directory, @p take_path() shall return @p{EBUSY}.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_TAKE_PATH_04}
 * - @hlrid{HLRQ_LIBC_RENAME_TAKE_PATH_06}: If @p path leads into no volume, or
 *   cannot be followed, @p take_path() shall return @p missing or the error
 *   number for it.
 *   @traced_from{SRQ_LIBC_FILE_022, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_RENAME_TAKE_PATH_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RENAME_TAKE_PATH_01}: If @p{__libc_path_take()} returns 0
 *   for @p path and @p{place}, and @p end at @p place is @p{PATH_ENDS_NAME},
 *   @p take_path() shall return 0.
 *   @traced_from{HLRQ_LIBC_RENAME_TAKE_PATH_01}
 * - @llrid{LLRQ_LIBC_RENAME_TAKE_PATH_02}: If @p{__libc_path_take()} returns 0,
 *   and @p end is @p{PATH_ENDS_SLASH}, @p take_path() shall return the result
 *   of @p{__libc_path_find()} for @p{place}.
 *   @traced_from{HLRQ_LIBC_RENAME_TAKE_PATH_02, HLRQ_LIBC_RENAME_TAKE_PATH_03}
 * - @llrid{LLRQ_LIBC_RENAME_TAKE_PATH_03}: If @p{__libc_path_take()} returns 0,
 *   and @p end is neither @p{PATH_ENDS_NAME} nor @p{PATH_ENDS_SLASH},
 *   @p take_path() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_RENAME_TAKE_PATH_04}
 * - @llrid{LLRQ_LIBC_RENAME_TAKE_PATH_04}: If @p{__libc_path_take()} does not
 *   return 0 with the errors @p{EBUSY} for the root directory and @p missing
 *   for a name in it, @p take_path() shall return its result.
 *   @traced_from{HLRQ_LIBC_RENAME_TAKE_PATH_05, HLRQ_LIBC_RENAME_TAKE_PATH_06}
 *
 * @design
 * 1. Set @p errors to @p{{ .root = EBUSY, .missing = missing }}.
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_04}
 * 2. Call @p{__libc_path_take()} with the arguments @p path, the address of
 *    @p errors and @p{place}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_01},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_02},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_03},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_04}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_01},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_02},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_03}
 *    1. If @p{place->end} is equal to @p{PATH_ENDS_SLASH}:
 *       @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_02}
 *       1. Call @p{__libc_path_find()} with the arguments @p place and the
 *          address of @p status, and store the result in @p error.
 *    2. Otherwise, if @p{place->end} is not equal to @p{PATH_ENDS_NAME}:
 *       @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_01},
 *       @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_03}
 *       1. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_03}
 * 4. Return @p error. @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_01},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_02},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_03},
 *    @llrref{LLRQ_LIBC_RENAME_TAKE_PATH_04}
 *
 * @calls
 * - `__libc_path_take()`
 * - `__libc_path_find()`
 */
static int take_path(const char *path, int missing, __libc_path_t *place)
{
    const __libc_path_errors_t errors = { .root = EBUSY, .missing = missing };
    struct stat status;
    int error = __libc_path_take(path, &errors, place);

    if (error != 0) {
        // The path leads to no file on a volume.
    } else if (place->end == PATH_ENDS_SLASH) {
        // It has to be a directory that exists.
        error = __libc_path_find(place, &status);
    } else if (place->end != PATH_ENDS_NAME) {
        error = EINVAL;
    } else {
        // The kernel looks for it.
    }

    return error;
}

/**
 * @funcname is_same_file
 *
 * @description
 * Tells whether two paths lead to the same file: then rename() has nothing to
 * do, also on a volume that the partition may only read.
 *
 * @params
 * @table
 * @row{from, __libc_path_t *, [in,out] Where the first path leads to. The
 *   search notes the volume in it.}
 * @row{to, __libc_path_t *, [in,out] Where the second one leads to, in the same
 *   way.}
 * @endtable
 *
 * @return Whether both are there, and are the same.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{one, struct stat, What is there for the first path}
 * @row{other, struct stat, What is there for the second one}
 * @row{is_same, bool, Whether it is the same file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RENAME_IS_SAME_FILE_01}: If both paths lead to the same
 *   file or directory, @p is_same_file() shall return true.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_IS_SAME_FILE_01}
 * - @hlrid{HLRQ_LIBC_RENAME_IS_SAME_FILE_02}: If they lead to two files, or
 *   there is nothing for one of them, @p is_same_file() shall return false.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_IS_SAME_FILE_02,
 *     LLRQ_LIBC_RENAME_IS_SAME_FILE_03, LLRQ_LIBC_RENAME_IS_SAME_FILE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RENAME_IS_SAME_FILE_01}: If @p{__libc_path_find()} returns
 *   0 for @p from and for @p{to}, and the members @p st_dev and the members
 *   @p st_ino of both results are equal, @p is_same_file() shall return true.
 *   @traced_from{HLRQ_LIBC_RENAME_IS_SAME_FILE_01}
 * - @llrid{LLRQ_LIBC_RENAME_IS_SAME_FILE_02}: If @p{__libc_path_find()} returns
 *   0 for both, and the members @p st_dev or the members @p st_ino are
 *   different, @p is_same_file() shall return false.
 *   @traced_from{HLRQ_LIBC_RENAME_IS_SAME_FILE_02}
 * - @llrid{LLRQ_LIBC_RENAME_IS_SAME_FILE_03}: If @p{__libc_path_find()} does
 *   not return 0 for @p{from}, @p is_same_file() shall return false without
 *   calling it for @p{to}.
 *   @traced_from{HLRQ_LIBC_RENAME_IS_SAME_FILE_02}
 * - @llrid{LLRQ_LIBC_RENAME_IS_SAME_FILE_04}: If @p{__libc_path_find()} returns
 *   0 for @p from and not for @p{to}, @p is_same_file() shall return false.
 *   @traced_from{HLRQ_LIBC_RENAME_IS_SAME_FILE_02}
 *
 * @design
 * 1. Set @p is_same to @p{false}. @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_03},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_04}
 * 2. If @p{__libc_path_find(from, &one)} is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_01},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_02},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_03},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_04}
 *    1. If @p{__libc_path_find(to, &other)} is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_01},
 *       @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_02},
 *       @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_04}
 *       1. Set @p is_same to whether @p{one.st_dev} is equal to
 *          @p{other.st_dev} and @p{one.st_ino} is equal to @p{other.st_ino}.
 *          @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_01},
 *          @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_02}
 * 3. Return @p is_same. @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_01},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_02},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_03},
 *    @llrref{LLRQ_LIBC_RENAME_IS_SAME_FILE_04}
 *
 * @calls
 * - `__libc_path_find()`
 */
static bool is_same_file(__libc_path_t *from, __libc_path_t *to)
{
    struct stat one;
    struct stat other;
    bool is_same = false;

    if (__libc_path_find(from, &one) == 0) {
        if (__libc_path_find(to, &other) == 0) {
            is_same = (one.st_dev == other.st_dev) &&
                      (one.st_ino == other.st_ino);
        }
    }

    return is_same;
}

/**
 * @funcname rename_file
 *
 * @description
 * Renames a file or a directory on its volume. The working directory keeps its
 * path: a directory in which it is isn't renamed, and it isn't replaced.
 *
 * @params
 * @table
 * @row{from, const __libc_path_t *, [in] Where the old path leads to.}
 * @row{to, const __libc_path_t *, [in] Where the new path leads to, in the same
 *   volume.}
 * @endtable
 *
 * @return 0; EBUSY if the working directory is concerned; an error number of
 *         the kernel.
 *
 * @globals
 * @table
 * @row{__libc_change_section, msection_t, The critical section of what changes
 *   the volumes, and of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_FILE_01}: If the working directory is in
 *   neither of them, and the kernel renames the file, @p rename_file() shall
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_FILE_01,
 *     LLRQ_LIBC_RENAME_RENAME_FILE_03}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_FILE_02}: If the working directory is one of
 *   them, or in one of them, @p rename_file() shall return @p{EBUSY}.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_FILE_02}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_FILE_03}: If the kernel does not rename the
 *   file, @p rename_file() shall return its error number.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_FILE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_FILE_01}: If @p{__libc_directory_is_in()}
 *   returns false for both paths, @p rename_file() shall call
 *   @p jet_file_rename() once with both paths in the volume and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_FILE_01,
 *     HLRQ_LIBC_RENAME_RENAME_FILE_03}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_FILE_02}: If @p{__libc_directory_is_in()}
 *   returns true for one of the paths, @p rename_file() shall return @p{EBUSY}
 *   without a system call.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_FILE_02}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_FILE_03}: @p rename_file() shall do all this
 *   in one stay in the critical section @p{__libc_change_section}.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_FILE_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_change_section}.
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_FILE_03}
 * 2. If @p{__libc_directory_is_in(from->path)} is true or
 *    @p{__libc_directory_is_in(to->path)} is true:
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_FILE_02}
 *    1. Set @p error to @p{EBUSY}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_RENAME_RENAME_FILE_01}
 *    1. Set @p error to @p{jet_file_rename(&from->file, &to->file)}.
 * 4. Call @p msection_leave() with the address of @p{__libc_change_section}.
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_FILE_03}
 * 5. Return @p error. @llrref{LLRQ_LIBC_RENAME_RENAME_FILE_01},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_FILE_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_directory_is_in()`
 * - jet_file_rename()
 * - msection_leave()
 */
static int rename_file(const __libc_path_t *from, const __libc_path_t *to)
{
    int error;

    msection_enter(&__libc_change_section);
    if (__libc_directory_is_in(from->path) ||
        __libc_directory_is_in(to->path)) {
        // The working directory keeps its path.
        error = EBUSY;
    } else {
        error = jet_file_rename(&from->file, &to->file);
    }
    msection_leave(&__libc_change_section);

    return error;
}

/**
 * @funcname rename_to
 *
 * @description
 * Gives a file or a directory another path.
 *
 * @params
 * @table
 * @row{from, __libc_path_t *, [in,out] Where the path of the file leads to. It
 *   can be changed after an error.}
 * @row{path, const char *, [in] The new path.}
 * @endtable
 *
 * @return 0, or the error number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, struct stat, What is there}
 * @row{to, __libc_path_t, Where the new path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_TO_01}: If @p from leads to a file or a
 *   directory that can get the path @p{path}, @p rename_to() shall rename it,
 *   in place of what was there, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_TO_01}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_TO_02}: If both paths lead to the same file,
 *   @p rename_to() shall change nothing and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_TO_02}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_TO_03}: If the file is there, and the new
 *   path is on another volume, @p rename_to() shall return @p{EXDEV}.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_TO_03}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_TO_04}: If the file is there, and the new
 *   path ends with a slash and leads to nothing, @p rename_to() shall return
 *   @p{ENOTDIR}.
 *   @traced_from{SRQ_LIBC_FILE_022, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_TO_04}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_TO_05}: If the file cannot be renamed for
 *   another reason, @p rename_to() shall return the error number for this
 *   reason.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_TO_01, LLRQ_LIBC_RENAME_RENAME_TO_05,
 *     LLRQ_LIBC_RENAME_RENAME_TO_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_TO_01}: If @p take_path() returns 0 for
 *   @p path and @p{EROFS}, @p is_same_file() returns false, and both paths are
 *   in the same volume, @p rename_to() shall call @p rename_file() once, and
 *   return the result of @p{__libc_path_error()} for @p to and a new name,
 *   called with that of @p{__libc_path_error()} for @p{from}, called with the
 *   result of @p{rename_file()}.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_TO_01, HLRQ_LIBC_RENAME_RENAME_TO_05}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_TO_02}: If @p take_path() returns 0, and
 *   @p is_same_file() returns true, @p rename_to() shall return 0 without
 *   calling @p{rename_file()}.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_TO_02}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_TO_03}: If @p take_path() returns 0,
 *   @p is_same_file() returns false, and the paths are in two volumes,
 *   @p rename_to() shall do the same as for one volume with @p{EXDEV} in place
 *   of the result of @p{rename_file()}, without calling it.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_TO_03}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_TO_04}: If @p take_path() returns
 *   @p{ENOENT}, @p end of the new path is @p{PATH_ENDS_SLASH}, and
 *   @p{__libc_path_find()} returns 0 for @p{from}, @p rename_to() shall return
 *   @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_TO_04}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_TO_05}: If @p take_path() returns
 *   @p{ENOENT}, @p end of the new path is @p{PATH_ENDS_SLASH}, and
 *   @p{__libc_path_find()} does not return 0 for @p{from}, @p rename_to() shall
 *   return its result.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_TO_05}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_TO_06}: If @p take_path() returns another
 *   error number, or @p{ENOENT} for a path that does not end with a slash,
 *   @p rename_to() shall return its result.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_TO_05}
 *
 * @design
 * 1. Call @p take_path() with the arguments @p path, @p{EROFS} and the address
 *    of @p to, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_01},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_02},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_03},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_04},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_05},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_06}
 * 2. If @p error is equal to @p{ENOENT} and @p{to.end} is equal to
 *    @p{PATH_ENDS_SLASH}: @llrref{LLRQ_LIBC_RENAME_RENAME_TO_04},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_05}
 *    1. Call @p{__libc_path_find()} with the arguments @p from and the address
 *       of @p status, and store the result in @p error.
 *       @llrref{LLRQ_LIBC_RENAME_RENAME_TO_05}
 *    2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_RENAME_RENAME_TO_04}
 *       1. Set @p error to @p{ENOTDIR}.
 * 3. Otherwise, if @p error is equal to @p 0 and @p{is_same_file(from, &to)} is
 *    false: @llrref{LLRQ_LIBC_RENAME_RENAME_TO_01},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_02},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_03}
 *    1. Set @p error to @p{EXDEV}. @llrref{LLRQ_LIBC_RENAME_RENAME_TO_03}
 *    2. If @p{to.file.volume} is equal to @p{from->file.volume}:
 *       @llrref{LLRQ_LIBC_RENAME_RENAME_TO_01}
 *       1. Set @p error to @p{rename_file(from, &to)}.
 *    3. Set @p error to @p{__libc_path_error(from, false, error)}.
 *       @llrref{LLRQ_LIBC_RENAME_RENAME_TO_01},
 *       @llrref{LLRQ_LIBC_RENAME_RENAME_TO_03}
 *    4. Set @p error to @p{__libc_path_error(&to, true, error)}.
 *       @llrref{LLRQ_LIBC_RENAME_RENAME_TO_01},
 *       @llrref{LLRQ_LIBC_RENAME_RENAME_TO_03}
 * 4. Return @p error. @llrref{LLRQ_LIBC_RENAME_RENAME_TO_01},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_02},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_03},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_04},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_05},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_TO_06}
 *
 * @calls
 * - take_path()
 * - `__libc_path_find()`
 * - is_same_file()
 * - rename_file()
 * - `__libc_path_error()`
 */
static int rename_to(__libc_path_t *from, const char *path)
{
    struct stat status;
    __libc_path_t to;
    int error = take_path(path, EROFS, &to);

    if ((error == ENOENT) && (to.end == PATH_ENDS_SLASH)) {
        error = __libc_path_find(from, &status);
        if (error == 0) {
            // Only a directory that exists can have such a name.
            error = ENOTDIR;
        }
    } else if (error != 0) {
        // No file can get this name.
    } else if (is_same_file(from, &to)) {
        // Two names of one file stay as they are.
    } else {
        error = EXDEV;
        if (to.file.volume == from->file.volume) {
            error = rename_file(from, &to);
        }
        error = __libc_path_error(from, false, error);
        error = __libc_path_error(&to, true, error);
    }

    return error;
}

/**
 * @funcname rename
 *
 * @description
 * Gives a file or a directory another name, or another place on its volume (C,
 * POSIX). What had the new name before is replaced: another partition that
 * looks for it finds either the old file or the new one.
 *
 * @params
 * @table
 * @row{old, const char *, [in] The path of the file or the directory.}
 * @row{new, const char *, [in] Its new path.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{from, __libc_path_t, Where the old path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_01}: If @p old leads to a file, and @p new
 *   to a name on the same volume that is free or that of a file, @p rename()
 *   shall give the file the new name in place of the old one and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_01}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_02}: If @p old leads to a directory, and
 *   @p new to a name on the same volume that is free or that of an empty
 *   directory, and is not in the directory itself, @p rename() shall give the
 *   directory the new name in place of the old one and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_01}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_03}: If both lead to the same file,
 *   @p rename() shall change nothing and return 0.
 *   @traced_from{SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_01}
 * - @hlrid{HLRQ_LIBC_RENAME_RENAME_04}: If the file cannot be renamed,
 *   @p rename() shall set @p errno to the error number for the reason, leave
 *   all files as they are and return -1.
 *   @traced_from{SRQ_LIBC_FILE_022, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_RENAME_RENAME_01, LLRQ_LIBC_RENAME_RENAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_01}: If @p take_path() returns 0 for @p old
 *   and @p{ENOENT}, @p rename() shall return the result of @p{__libc_result()}
 *   for that of @p rename_to() for it and @p{new}.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_01, HLRQ_LIBC_RENAME_RENAME_02,
 *     HLRQ_LIBC_RENAME_RENAME_03, HLRQ_LIBC_RENAME_RENAME_04}
 * - @llrid{LLRQ_LIBC_RENAME_RENAME_02}: If @p take_path() does not return 0,
 *   @p rename() shall return the result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_RENAME_RENAME_04}
 *
 * @design
 * 1. Call @p take_path() with the arguments @p old, @p{ENOENT} and the address
 *    of @p from, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_01}, @llrref{LLRQ_LIBC_RENAME_RENAME_02}
 * 2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_RENAME_RENAME_01}
 *    1. Set @p error to @p{rename_to(&from, new)}.
 * 3. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_RENAME_RENAME_01},
 *    @llrref{LLRQ_LIBC_RENAME_RENAME_02}
 *
 * @calls
 * - take_path()
 * - rename_to()
 * - `__libc_result()`
 */
/*
	MISRA C:2025 Rule 21.6 deviation: this file implements rename() of libc.
*/
int rename(const char *old, const char *new)
{
    __libc_path_t from;
    int error = take_path(old, ENOENT, &from);

    if (error == 0) {
        error = rename_to(&from, new);
    }

    return __libc_result(error);
}
