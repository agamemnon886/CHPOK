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

// access() of libc.

/**
 * @file
 * access().
 */

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname permissions_for
 *
 * @description
 * Gives the permissions that a file needs for what access() is asked for. All
 * partitions are the same user, to whom every file belongs.
 *
 * @params
 * @table
 * @row{wanted, unsigned int, [in] R_OK, W_OK and X_OK, or none of them.}
 * @endtable
 *
 * @return The bits of a mode.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mode, mode_t, The bits to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}: @p permissions_for() shall
 *   return the permission of the user to read for @p{R_OK}, to write for
 *   @p{W_OK} and to execute or search for @p{X_OK}, for each of them that is in
 *   @p{wanted}.
 *   @traced_from{SRQ_LIBC_FILE_016}
 *   @traces_to{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}: @p permissions_for() shall set
 *   @p{S_IRUSR} in its result if and only if @p wanted has @p{R_OK},
 *   @p{S_IWUSR} if and only if it has @p{W_OK}, and @p{S_IXUSR} if and only if
 *   it has @p{X_OK}.
 *   @traced_from{HLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 *
 * @design
 * 1. Set @p mode to @p{0U}. @llrref{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 * 2. If @p{(wanted & (unsigned int) R_OK)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 *    1. Set the bits @p{S_IRUSR} in @p mode.
 * 3. If @p{(wanted & (unsigned int) W_OK)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 *    1. Set the bits @p{S_IWUSR} in @p mode.
 * 4. If @p{(wanted & (unsigned int) X_OK)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 *    1. Set the bits @p{S_IXUSR} in @p mode.
 * 5. Return @p mode. @llrref{LLRQ_LIBC_ACCESS_PERMISSIONS_FOR_01}
 *
 * @calls
 * None.
 */
static mode_t permissions_for(unsigned int wanted)
{
    mode_t mode = 0U;

    if ((wanted & (unsigned int) R_OK) != 0U) {
        mode |= S_IRUSR;
    }
    if ((wanted & (unsigned int) W_OK) != 0U) {
        mode |= S_IWUSR;
    }
    if ((wanted & (unsigned int) X_OK) != 0U) {
        mode |= S_IXUSR;
    }

    return mode;
}

/**
 * @funcname access
 *
 * @description
 * Tells whether the partition may do something with a file (POSIX). Before it
 * does it, another thread can change that.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the file.}
 * @row{amode, int, [in] What: R_OK, W_OK and X_OK, or F_OK to ask only whether
 *   it is there.}
 * @endtable
 *
 * @return 0 if it may, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{known, const unsigned int, The bits that amode can have}
 * @row{needed, const mode_t, The permissions that the file needs}
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{status, struct stat, What is there}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ACCESS_ACCESS_01}: If the file @p path is there, and the
 *   partition may do with it all that @p amode asks for, @p access() shall
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_016}
 *   @traces_to{LLRQ_LIBC_ACCESS_ACCESS_01}
 * - @hlrid{HLRQ_LIBC_ACCESS_ACCESS_02}: If the permissions of the file do not
 *   allow all of it, @p access() shall set @p errno to @p{EACCES} and return
 *   -1.
 *   @traced_from{SRQ_LIBC_FILE_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ACCESS_ACCESS_04}
 * - @hlrid{HLRQ_LIBC_ACCESS_ACCESS_03}: If @p amode has @p{W_OK}, and the
 *   partition may only read the volume of the file, or the memory block of the
 *   shared memory object, @p access() shall set @p errno to @p{EROFS} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_FILE_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ACCESS_ACCESS_05}
 * - @hlrid{HLRQ_LIBC_ACCESS_ACCESS_04}: If @p amode has a bit of none of them,
 *   @p access() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ACCESS_ACCESS_02}
 * - @hlrid{HLRQ_LIBC_ACCESS_ACCESS_05}: If the file is not there, @p access()
 *   shall set @p errno to the error number for the path and return -1.
 *   @traced_from{SRQ_LIBC_FILE_016, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ACCESS_ACCESS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ACCESS_ACCESS_01}: If @p amode has no bits but those of
 *   @p{R_OK}, @p{W_OK} and @p{X_OK}, @p{__libc_path_resolve()} and
 *   @p{__libc_path_find()} return 0 for @p{path}, the mode that is found has
 *   all bits that @p permissions_for() returns for @p{amode}, and these are
 *   without @p{S_IWUSR} or @p may_write of the path is true, @p access() shall
 *   return the result of @p{__libc_result()} for 0.
 *   @traced_from{HLRQ_LIBC_ACCESS_ACCESS_01}
 * - @llrid{LLRQ_LIBC_ACCESS_ACCESS_02}: If @p amode has another bit,
 *   @p access() shall return the result of @p{__libc_result()} for @p{EINVAL}
 *   without looking at @p{path}.
 *   @traced_from{HLRQ_LIBC_ACCESS_ACCESS_04}
 * - @llrid{LLRQ_LIBC_ACCESS_ACCESS_03}: If @p{__libc_path_resolve()} or then
 *   @p{__libc_path_find()} does not return 0, @p access() shall return the
 *   result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_ACCESS_ACCESS_05}
 * - @llrid{LLRQ_LIBC_ACCESS_ACCESS_04}: If both return 0, and the mode that is
 *   found lacks a bit that @p permissions_for() returns, @p access() shall
 *   return the result of @p{__libc_result()} for @p{EACCES}.
 *   @traced_from{HLRQ_LIBC_ACCESS_ACCESS_02}
 * - @llrid{LLRQ_LIBC_ACCESS_ACCESS_05}: If both return 0, the mode has all
 *   these bits, @p{S_IWUSR} is one of them, and @p may_write of the path is
 *   false, @p access() shall return the result of @p{__libc_result()} for
 *   @p{EROFS}.
 *   @traced_from{HLRQ_LIBC_ACCESS_ACCESS_03}
 *
 * @design
 * 1. Set @p known to
 *    @p{(unsigned int) R_OK | (unsigned int) W_OK | (unsigned int) X_OK}.
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_01}, @llrref{LLRQ_LIBC_ACCESS_ACCESS_02}
 * 2. Set @p needed to @p{permissions_for((unsigned int) amode)}.
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_01}, @llrref{LLRQ_LIBC_ACCESS_ACCESS_04},
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_05}
 * 3. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_ACCESS_ACCESS_02}
 * 4. If @p{((unsigned int) amode & ~known)} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_01}, @llrref{LLRQ_LIBC_ACCESS_ACCESS_03}
 *    1. Call @p{__libc_path_resolve()} with the arguments @p path and the
 *       address of @p place, and store the result in @p error.
 * 5. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_ACCESS_ACCESS_01},
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_03}
 *    1. Call @p{__libc_path_find()} with the addresses of @p place and
 *       @p{status}, and store the result in @p error.
 * 6. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_ACCESS_ACCESS_01},
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_04}, @llrref{LLRQ_LIBC_ACCESS_ACCESS_05}
 *    1. If @p{(status.st_mode & needed)} is not equal to @p{needed}:
 *       @llrref{LLRQ_LIBC_ACCESS_ACCESS_04}
 *       1. Set @p error to @p{EACCES}.
 *    2. Otherwise, if @p{(needed & S_IWUSR)} is not equal to @p{0U} and
 *       @p{place.may_write} is false: @llrref{LLRQ_LIBC_ACCESS_ACCESS_01},
 *       @llrref{LLRQ_LIBC_ACCESS_ACCESS_05}
 *       1. Set @p error to @p{EROFS}. @llrref{LLRQ_LIBC_ACCESS_ACCESS_05}
 * 7. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_ACCESS_ACCESS_01},
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_02}, @llrref{LLRQ_LIBC_ACCESS_ACCESS_03},
 *    @llrref{LLRQ_LIBC_ACCESS_ACCESS_04}, @llrref{LLRQ_LIBC_ACCESS_ACCESS_05}
 *
 * @calls
 * - permissions_for()
 * - `__libc_path_resolve()`
 * - `__libc_path_find()`
 * - `__libc_result()`
 */
int access(const char *path, int amode)
{
    const unsigned int known = (unsigned int) R_OK | (unsigned int) W_OK |
                               (unsigned int) X_OK;
    const mode_t needed = permissions_for((unsigned int) amode);
    __libc_path_t place;
    struct stat status;
    int error = EINVAL;

    if (((unsigned int) amode & ~known) == 0U) {
        error = __libc_path_resolve(path, &place);
    }
    if (error == 0) {
        error = __libc_path_find(&place, &status);
    }
    if (error != 0) {
        // There is no such file.
    } else if ((status.st_mode & needed) != needed) {
        error = EACCES;
    } else if (((needed & S_IWUSR) != 0U) && !place.may_write) {
        error = EROFS;
    } else {
        // The partition may do all of it.
    }

    return __libc_result(error);
}
