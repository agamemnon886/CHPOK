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

// link() of libc.

/**
 * @file
 * link().
 */

#include <errno.h>
#include <stdbool.h>
#include <unistd.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname link_to
 *
 * @description
 * Gives a file another name.
 *
 * @params
 * @table
 * @row{from, __libc_path_t *, [in,out] Where the path of the file leads to. It
 *   can be changed after an error.}
 * @row{path, const char *, [in] The path of the new name.}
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
 * @row{to, __libc_path_t, Where the path of the new name leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LINK_LINK_TO_01}: If @p from leads to a file, and @p path
 *   to a name that is free, in a directory of the same volume that the
 *   partition may change, @p link_to() shall give the file this name, too, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_021}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_TO_01}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_TO_02}: If the name is that of a file or a
 *   directory, or @p path leads to the root directory, @p link_to() shall
 *   return @p{EEXIST}.
 *   @traced_from{SRQ_LIBC_FILE_021}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_TO_01, LLRQ_LIBC_LINK_LINK_TO_03,
 *     LLRQ_LIBC_LINK_LINK_TO_04}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_TO_03}: If the file is there, and the directory
 *   for the name is on another volume, @p link_to() shall return @p{EXDEV}.
 *   @traced_from{SRQ_LIBC_FILE_021}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_TO_02}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_TO_04}: If the name would be in the root
 *   directory, or on a volume that the partition may only read, @p link_to()
 *   shall return @p{EROFS}.
 *   @traced_from{SRQ_LIBC_FILE_021}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_TO_01, LLRQ_LIBC_LINK_LINK_TO_04}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_TO_05}: If @p path ends with a slash and leads
 *   to no directory, @p link_to() shall return @p{ENOENT} if there is nothing
 *   and @p{ENOTDIR} if there is a file.
 *   @traced_from{SRQ_LIBC_FILE_021, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_TO_03}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_TO_06}: If the file cannot get the name for
 *   another reason, @p link_to() shall return the error number for this reason.
 *   @traced_from{SRQ_LIBC_FILE_021}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_TO_01, LLRQ_LIBC_LINK_LINK_TO_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LINK_LINK_TO_01}: If @p{__libc_path_take()} returns 0 for
 *   @p{path}, the path ends with a name, and both paths are in the same volume,
 *   @p link_to() shall call @p jet_file_link() once with the paths in the
 *   volume, and return the result of @p{__libc_path_error()} for @p to and a
 *   new name, called with that of @p{__libc_path_error()} for @p{from}, called
 *   with the result of @p{jet_file_link()}.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_TO_01, HLRQ_LIBC_LINK_LINK_TO_02,
 *     HLRQ_LIBC_LINK_LINK_TO_04, HLRQ_LIBC_LINK_LINK_TO_06}
 * - @llrid{LLRQ_LIBC_LINK_LINK_TO_02}: If @p{__libc_path_take()} returns 0, the
 *   path ends with a name, and the paths are in two volumes, @p link_to() shall
 *   do the same with @p{EXDEV} in place of the result of @p{jet_file_link()},
 *   without calling it.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_TO_03}
 * - @llrid{LLRQ_LIBC_LINK_LINK_TO_03}: If @p{__libc_path_take()} returns 0, and
 *   the path ends with something else than a name, @p link_to() shall return
 *   the result of @p{__libc_path_refuse()} for @p{EEXIST}.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_TO_02, HLRQ_LIBC_LINK_LINK_TO_05}
 * - @llrid{LLRQ_LIBC_LINK_LINK_TO_04}: If @p{__libc_path_take()} does not
 *   return 0 with the errors @p{EEXIST} for the root directory and @p{EROFS}
 *   for a name in it, @p link_to() shall return its result.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_TO_02, HLRQ_LIBC_LINK_LINK_TO_04,
 *     HLRQ_LIBC_LINK_LINK_TO_06}
 *
 * @design
 * 1. Set @p errors to @p{{ .root = EEXIST, .missing = EROFS }}.
 *    @llrref{LLRQ_LIBC_LINK_LINK_TO_04}
 * 2. Call @p{__libc_path_take()} with the arguments @p path and the addresses
 *    of @p errors and @p{to}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_LINK_LINK_TO_01}, @llrref{LLRQ_LIBC_LINK_LINK_TO_02},
 *    @llrref{LLRQ_LIBC_LINK_LINK_TO_03}, @llrref{LLRQ_LIBC_LINK_LINK_TO_04}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_LINK_LINK_TO_01},
 *    @llrref{LLRQ_LIBC_LINK_LINK_TO_02}, @llrref{LLRQ_LIBC_LINK_LINK_TO_03}
 *    1. If @p{to.end} is not equal to @p{PATH_ENDS_NAME}:
 *       @llrref{LLRQ_LIBC_LINK_LINK_TO_03}
 *       1. Set @p error to @p{__libc_path_refuse(&to, EEXIST)}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_LINK_LINK_TO_01},
 *       @llrref{LLRQ_LIBC_LINK_LINK_TO_02}
 *       1. Set @p error to @p{EXDEV}. @llrref{LLRQ_LIBC_LINK_LINK_TO_02}
 *       2. If @p{to.file.volume} is equal to @p{from->file.volume}:
 *          @llrref{LLRQ_LIBC_LINK_LINK_TO_01}
 *          1. Set @p error to @p{jet_file_link(&from->file, &to.file)}.
 *       3. Set @p error to @p{__libc_path_error(from, false, error)}.
 *       4. Set @p error to @p{__libc_path_error(&to, true, error)}.
 * 4. Return @p error. @llrref{LLRQ_LIBC_LINK_LINK_TO_01},
 *    @llrref{LLRQ_LIBC_LINK_LINK_TO_02}, @llrref{LLRQ_LIBC_LINK_LINK_TO_03},
 *    @llrref{LLRQ_LIBC_LINK_LINK_TO_04}
 *
 * @calls
 * - `__libc_path_take()`
 * - `__libc_path_refuse()`
 * - jet_file_link()
 * - `__libc_path_error()`
 */
static int link_to(__libc_path_t *from, const char *path)
{
    const __libc_path_errors_t errors = { .root = EEXIST, .missing = EROFS };
    __libc_path_t to;
    int error = __libc_path_take(path, &errors, &to);

    if (error != 0) {
        // No file can have such a name.
    } else if (to.end != PATH_ENDS_NAME) {
        error = __libc_path_refuse(&to, EEXIST);
    } else {
        error = EXDEV;
        if (to.file.volume == from->file.volume) {
            error = jet_file_link(&from->file, &to.file);
        }
        error = __libc_path_error(from, false, error);
        error = __libc_path_error(&to, true, error);
    }

    return error;
}

/**
 * @funcname link
 *
 * @description
 * Gives a file another name, on the same volume (POSIX). Both names are equal
 * then: the file is there as long as it has one.
 *
 * @params
 * @table
 * @row{path1, const char *, [in] The path of the file.}
 * @row{path2, const char *, [in] The path of the new name.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{errors, const __libc_path_errors_t, The error numbers for a path that
 *   leads into no volume}
 * @row{from, __libc_path_t, Where the path of the file leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LINK_LINK_01}: If @p path1 leads to a file, and @p path2
 *   to a name on the same volume that it can get, @p link() shall give the file
 *   this name, too, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_021}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_01}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_02}: If @p path1 leads to a directory, @p link()
 *   shall set @p errno to @p{EPERM} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_021, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_01, LLRQ_LIBC_LINK_LINK_02,
 *     LLRQ_LIBC_LINK_LINK_03}
 * - @hlrid{HLRQ_LIBC_LINK_LINK_03}: If the file cannot get the name for
 *   another reason, @p link() shall set @p errno to the error number for this
 *   reason and return -1.
 *   @traced_from{SRQ_LIBC_FILE_021, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LINK_LINK_01, LLRQ_LIBC_LINK_LINK_02,
 *     LLRQ_LIBC_LINK_LINK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LINK_LINK_01}: If @p{__libc_path_take()} returns 0 for
 *   @p path1 and the path ends with a name, @p link() shall return the result
 *   of @p{__libc_result()} for that of @p link_to() for it and @p{path2}.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_01, HLRQ_LIBC_LINK_LINK_02,
 *     HLRQ_LIBC_LINK_LINK_03}
 * - @llrid{LLRQ_LIBC_LINK_LINK_02}: If @p{__libc_path_take()} returns 0 and the
 *   path ends with something else than a name, @p link() shall return the
 *   result of @p{__libc_result()} for that of @p{__libc_path_refuse()} for
 *   @p{EPERM}.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_02, HLRQ_LIBC_LINK_LINK_03}
 * - @llrid{LLRQ_LIBC_LINK_LINK_03}: If @p{__libc_path_take()} does not return 0
 *   with the errors @p{EPERM} for the root directory and @p{ENOENT} for a name
 *   in it, @p link() shall return the result of @p{__libc_result()} for its
 *   result.
 *   @traced_from{HLRQ_LIBC_LINK_LINK_02, HLRQ_LIBC_LINK_LINK_03}
 *
 * @design
 * 1. Set @p errors to @p{{ .root = EPERM, .missing = ENOENT }}.
 *    @llrref{LLRQ_LIBC_LINK_LINK_03}
 * 2. Call @p{__libc_path_take()} with the arguments @p path1 and the addresses
 *    of @p errors and @p{from}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_LINK_LINK_01}, @llrref{LLRQ_LIBC_LINK_LINK_02},
 *    @llrref{LLRQ_LIBC_LINK_LINK_03}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_LINK_LINK_01},
 *    @llrref{LLRQ_LIBC_LINK_LINK_02}
 *    1. If @p{from.end} is not equal to @p{PATH_ENDS_NAME}:
 *       @llrref{LLRQ_LIBC_LINK_LINK_02}
 *       1. Set @p error to @p{__libc_path_refuse(&from, EPERM)}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_LINK_LINK_01}
 *       1. Set @p error to @p{link_to(&from, path2)}.
 * 4. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_LINK_LINK_01},
 *    @llrref{LLRQ_LIBC_LINK_LINK_02}, @llrref{LLRQ_LIBC_LINK_LINK_03}
 *
 * @calls
 * - `__libc_path_take()`
 * - `__libc_path_refuse()`
 * - link_to()
 * - `__libc_result()`
 */
int link(const char *path1, const char *path2)
{
    const __libc_path_errors_t errors = { .root = EPERM, .missing = ENOENT };
    __libc_path_t from;
    int error = __libc_path_take(path1, &errors, &from);

    if (error != 0) {
        // The path leads to no file on a volume.
    } else if (from.end != PATH_ENDS_NAME) {
        error = __libc_path_refuse(&from, EPERM);
    } else {
        error = link_to(&from, path2);
    }

    return __libc_result(error);
}
