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

// mkdir() of libc.

/**
 * @file
 * mkdir().
 */

#include <errno.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname mkdir
 *
 * @description
 * Creates a directory (POSIX). It is empty. Nobody can create one in the root
 * directory, which has only the volumes of the configuration.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the new directory, which may end
 *   with a slash.}
 * @row{mode, mode_t, [in] Its permissions, before those of umask() are taken
 *   away.}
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
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MKDIR_MKDIR_01}: If @p path leads to a name that is free,
 *   in a directory on a volume that the partition may change, @p mkdir() shall
 *   create an empty directory there, with the permissions of @p mode but those
 *   that @p umask() has taken away, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_017, SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_MKDIR_MKDIR_01}
 * - @hlrid{HLRQ_LIBC_MKDIR_MKDIR_02}: If there is a file or a directory with
 *   this name, @p mkdir() shall set @p errno to @p{EEXIST} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MKDIR_MKDIR_01, LLRQ_LIBC_MKDIR_MKDIR_02}
 * - @hlrid{HLRQ_LIBC_MKDIR_MKDIR_03}: If the directory would be in the root
 *   directory, or on a volume that the partition may only read, @p mkdir()
 *   shall set @p errno to @p{EROFS} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MKDIR_MKDIR_01, LLRQ_LIBC_MKDIR_MKDIR_02}
 * - @hlrid{HLRQ_LIBC_MKDIR_MKDIR_04}: If it cannot be created for another
 *   reason, @p mkdir() shall set @p errno to the error number for this reason
 *   and return -1.
 *   @traced_from{SRQ_LIBC_FILE_017, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MKDIR_MKDIR_01, LLRQ_LIBC_MKDIR_MKDIR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MKDIR_MKDIR_01}: If @p{__libc_path_take()} returns 0 for
 *   @p{path}, @p mkdir() shall call @p jet_file_make_directory() once with the
 *   path in the volume and the result of @p{__libc_file_mode()} for @p{mode},
 *   and return the result of @p{__libc_result()} for that of
 *   @p{__libc_path_error()} for its result and a new name.
 *   @traced_from{HLRQ_LIBC_MKDIR_MKDIR_01, HLRQ_LIBC_MKDIR_MKDIR_02,
 *     HLRQ_LIBC_MKDIR_MKDIR_03, HLRQ_LIBC_MKDIR_MKDIR_04}
 * - @llrid{LLRQ_LIBC_MKDIR_MKDIR_02}: If @p{__libc_path_take()} does not return
 *   0 with the errors @p{EEXIST} for the root directory and @p{EROFS} for a
 *   name in it, @p mkdir() shall return the result of @p{__libc_result()} for
 *   its result without a system call.
 *   @traced_from{HLRQ_LIBC_MKDIR_MKDIR_02, HLRQ_LIBC_MKDIR_MKDIR_03,
 *     HLRQ_LIBC_MKDIR_MKDIR_04}
 *
 * @design
 * 1. Set @p errors to @p{{ .root = EEXIST, .missing = EROFS }}.
 *    @llrref{LLRQ_LIBC_MKDIR_MKDIR_02}
 * 2. Call @p{__libc_path_take()} with the arguments @p path and the addresses
 *    of @p errors and @p{place}, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_MKDIR_MKDIR_01}, @llrref{LLRQ_LIBC_MKDIR_MKDIR_02}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_MKDIR_MKDIR_01}
 *    1. Call @p jet_file_make_directory() with the address of @p{place.file}
 *       and @p{__libc_file_mode(mode)}, and store the result in @p error.
 *    2. Set @p error to @p{__libc_path_error(&place, true, error)}.
 * 4. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_MKDIR_MKDIR_01},
 *    @llrref{LLRQ_LIBC_MKDIR_MKDIR_02}
 *
 * @calls
 * - `__libc_path_take()`
 * - jet_file_make_directory()
 * - `__libc_file_mode()`
 * - `__libc_path_error()`
 * - `__libc_result()`
 */
int mkdir(const char *path, mode_t mode)
{
    const __libc_path_errors_t errors = { .root = EEXIST, .missing = EROFS };
    __libc_path_t place;
    int error = __libc_path_take(path, &errors, &place);

    if (error == 0) {
        error = jet_file_make_directory(&place.file, __libc_file_mode(mode));
        error = __libc_path_error(&place, true, error);
    }

    return __libc_result(error);
}
