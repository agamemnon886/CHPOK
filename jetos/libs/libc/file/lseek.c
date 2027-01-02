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

// lseek() of libc.

/**
 * @file
 * lseek().
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname size_of
 *
 * @description
 * Gives the size of an open file. The caller is in its critical section, so
 * nobody closes it.
 *
 * @params
 * @table
 * @row{descriptor, const __libc_descriptor_t *, [in] What its descriptor refers
 *   to: a file or directory, or the root directory.}
 * @endtable
 *
 * @return Its size in bytes, 0 for the root directory.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, jet_file_status_t, What the kernel tells about the file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LSEEK_SIZE_OF_01}: If @p descriptor is that of a file on a
 *   volume, @p size_of() shall return its size.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_SIZE_OF_01}
 * - @hlrid{HLRQ_LIBC_LSEEK_SIZE_OF_02}: If it is that of the root directory,
 *   @p size_of() shall return 0.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_SIZE_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LSEEK_SIZE_OF_01}: If the @p type of @p descriptor is
 *   @p{DESCRIPTOR_FILE}, @p size_of() shall call @p jet_file_get_status() once
 *   with its @p object and return the @p size of the status.
 *   @traced_from{HLRQ_LIBC_LSEEK_SIZE_OF_01}
 * - @llrid{LLRQ_LIBC_LSEEK_SIZE_OF_02}: If the @p type is not
 *   @p{DESCRIPTOR_FILE}, @p size_of() shall return 0 without a system call.
 *   @traced_from{HLRQ_LIBC_LSEEK_SIZE_OF_02}
 *
 * @design
 * 1. Set @p status to a status with the @p size @p{0U} and 0 in all other
 *    members. @llrref{LLRQ_LIBC_LSEEK_SIZE_OF_02}
 * 2. If @p{descriptor->type} is equal to @p{DESCRIPTOR_FILE}:
 *    @llrref{LLRQ_LIBC_LSEEK_SIZE_OF_01}
 *    1. Call @p jet_file_get_status() with the arguments @p{descriptor->object}
 *       and the address of @p status, and discard the result.
 * 3. Return @p{(off_t) status.size}. @llrref{LLRQ_LIBC_LSEEK_SIZE_OF_01},
 *    @llrref{LLRQ_LIBC_LSEEK_SIZE_OF_02}
 *
 * @calls
 * - jet_file_get_status()
 */
static off_t size_of(const __libc_descriptor_t *descriptor)
{
    // That of the root directory is 0.
    jet_file_status_t status = { .size = 0U };

    if (descriptor->type == DESCRIPTOR_FILE) {
        // The file is open, so this doesn't fail.
        (void) jet_file_get_status(descriptor->object, &status);
    }

    return (off_t) status.size;
}

/**
 * @funcname find_hole
 *
 * @description
 * Finds the next data or the next hole of a file from a place on. A file on a
 * volume has no holes but the one that each file has behind its end.
 *
 * @params
 * @table
 * @row{size, off_t, [in] The size of the file.}
 * @row{offset, off_t, [in] The place.}
 * @row{whence, int, [in] SEEK_DATA or SEEK_HOLE.}
 * @row{result, off_t *, [out] Where the data or the hole begins.}
 * @endtable
 *
 * @return 0, or ENXIO if there is none.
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
 * - @hlrid{HLRQ_LIBC_LSEEK_FIND_HOLE_01}: If @p offset is in the file or before
 *   it, and @p whence is @p{SEEK_HOLE}, @p find_hole() shall store the size of
 *   the file at @p result and return 0.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_FIND_HOLE_01}
 * - @hlrid{HLRQ_LIBC_LSEEK_FIND_HOLE_02}: If @p offset is in the file or before
 *   it, and @p whence is @p{SEEK_DATA}, @p find_hole() shall store @p offset at
 *   @p{result}, or 0 if it is negative, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_FIND_HOLE_02, LLRQ_LIBC_LSEEK_FIND_HOLE_03}
 * - @hlrid{HLRQ_LIBC_LSEEK_FIND_HOLE_03}: If @p offset is not before the end of
 *   the file, @p find_hole() shall return @p{ENXIO}.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_FIND_HOLE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LSEEK_FIND_HOLE_01}: If @p offset is less than @p size and
 *   @p whence is @p{SEEK_HOLE}, @p find_hole() shall store @p size at @p result
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_LSEEK_FIND_HOLE_01}
 * - @llrid{LLRQ_LIBC_LSEEK_FIND_HOLE_02}: If @p offset is less than @p size and
 *   greater than 0, and @p whence is not @p{SEEK_HOLE}, @p find_hole() shall
 *   store @p offset at @p result and return 0.
 *   @traced_from{HLRQ_LIBC_LSEEK_FIND_HOLE_02}
 * - @llrid{LLRQ_LIBC_LSEEK_FIND_HOLE_03}: If @p offset is less than @p size and
 *   not greater than 0, and @p whence is not @p{SEEK_HOLE}, @p find_hole()
 *   shall store 0 at @p result and return 0.
 *   @traced_from{HLRQ_LIBC_LSEEK_FIND_HOLE_02}
 * - @llrid{LLRQ_LIBC_LSEEK_FIND_HOLE_04}: If @p offset is not less than
 *   @p{size}, @p find_hole() shall return @p{ENXIO} without writing.
 *   @traced_from{HLRQ_LIBC_LSEEK_FIND_HOLE_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_01},
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_02},
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_03}
 * 2. If @p offset is greater than or equal to @p{size}:
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_04}
 *    1. Set @p error to @p{ENXIO}.
 * 3. Otherwise, if @p whence is equal to @p{SEEK_HOLE}:
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_01}
 *    1. Set @p{*result} to @p size.
 * 4. Otherwise, if @p offset is greater than @p{0}:
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_02}
 *    1. Set @p{*result} to @p offset.
 * 5. Otherwise: @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_03}
 *    1. Set @p{*result} to @p 0.
 * 6. Return @p error. @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_01},
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_02},
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_03},
 *    @llrref{LLRQ_LIBC_LSEEK_FIND_HOLE_04}
 *
 * @calls
 * None.
 */
static int find_hole(off_t size, off_t offset, int whence, off_t *result)
{
    int error = 0;

    if (offset >= size) {
        error = ENXIO;
    } else if (whence == SEEK_HOLE) {
        // The only hole begins at the end of the file.
        *result = size;
    } else if (offset > 0) {
        *result = offset;
    } else {
        *result = 0;
    }

    return error;
}

/**
 * @funcname add_offset
 *
 * @description
 * Adds an offset to a place in a file.
 *
 * @params
 * @table
 * @row{base, off_t, [in] The place, which is not negative.}
 * @row{offset, off_t, [in] The offset, which may be negative.}
 * @row{result, off_t *, [out] The sum.}
 * @endtable
 *
 * @return 0; EOVERFLOW if the sum is too large for its type; EINVAL if it is
 *         negative.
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
 * - @hlrid{HLRQ_LIBC_LSEEK_ADD_OFFSET_01}: If the sum is a place that a file
 *   can have, @p add_offset() shall store it at @p result and return 0.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_ADD_OFFSET_01}
 * - @hlrid{HLRQ_LIBC_LSEEK_ADD_OFFSET_02}: If the sum is too large for an
 *   @p{off_t}, @p add_offset() shall return @p{EOVERFLOW}.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_ADD_OFFSET_02}
 * - @hlrid{HLRQ_LIBC_LSEEK_ADD_OFFSET_03}: If the sum is negative,
 *   @p add_offset() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_ADD_OFFSET_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LSEEK_ADD_OFFSET_01}: If @p offset is not greater than
 *   @p{LLONG_MAX} minus @p{base}, and the sum of both is not negative,
 *   @p add_offset() shall store it at @p result and return 0.
 *   @traced_from{HLRQ_LIBC_LSEEK_ADD_OFFSET_01}
 * - @llrid{LLRQ_LIBC_LSEEK_ADD_OFFSET_02}: If @p offset is greater than
 *   @p{LLONG_MAX} minus @p{base}, @p add_offset() shall return @p{EOVERFLOW}
 *   without writing.
 *   @traced_from{HLRQ_LIBC_LSEEK_ADD_OFFSET_02}
 * - @llrid{LLRQ_LIBC_LSEEK_ADD_OFFSET_03}: If @p offset is not greater than
 *   @p{LLONG_MAX} minus @p{base}, and the sum of both is negative,
 *   @p add_offset() shall return @p{EINVAL} without writing.
 *   @traced_from{HLRQ_LIBC_LSEEK_ADD_OFFSET_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_01}
 * 2. If @p offset is greater than @p{((off_t) LLONG_MAX - base)}:
 *    @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_02}
 *    1. Set @p error to @p{EOVERFLOW}.
 * 3. Otherwise, if @p{(base + offset)} is less than @p{0}:
 *    @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_03}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_01}
 *    1. Set @p{*result} to @p{base + offset}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_01},
 *    @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_02},
 *    @llrref{LLRQ_LIBC_LSEEK_ADD_OFFSET_03}
 *
 * @calls
 * None.
 */
static int add_offset(off_t base, off_t offset, off_t *result)
{
    int error = 0;

    if (offset > ((off_t) LLONG_MAX - base)) {
        error = EOVERFLOW;
    } else if ((base + offset) < 0) {
        error = EINVAL;
    } else {
        *result = base + offset;
    }

    return error;
}

/**
 * @funcname move
 *
 * @description
 * Moves the offset of an open file. The caller is in its critical section.
 *
 * @params
 * @table
 * @row{file, __libc_file_t *, [in,out] What the library knows of the open
 *   file.}
 * @row{descriptor, const __libc_descriptor_t *, [in] What its descriptor refers
 *   to: a file or directory, or the root directory.}
 * @row{offset, off_t, [in] The offset.}
 * @row{whence, int, [in] What it counts from.}
 * @endtable
 *
 * @return 0, or the error number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, off_t, The new offset}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LSEEK_MOVE_01}: If @p whence is @p{SEEK_SET}, @p{SEEK_CUR}
 *   or @p{SEEK_END}, and the sum is a place that a file can have, @p move()
 *   shall set the offset of the file to @p offset bytes from its start, from
 *   its present offset or from its end, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_MOVE_01, LLRQ_LIBC_LSEEK_MOVE_02,
 *     LLRQ_LIBC_LSEEK_MOVE_03, LLRQ_LIBC_LSEEK_MOVE_06}
 * - @hlrid{HLRQ_LIBC_LSEEK_MOVE_02}: If @p whence is @p{SEEK_DATA} or
 *   @p{SEEK_HOLE}, and there is one from @p offset on, @p move() shall set the
 *   offset of the file to its beginning, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_MOVE_04, LLRQ_LIBC_LSEEK_MOVE_06}
 * - @hlrid{HLRQ_LIBC_LSEEK_MOVE_03}: If @p whence is another number, @p move()
 *   shall return @p{EINVAL}, and the offset stays.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_MOVE_05}
 * - @hlrid{HLRQ_LIBC_LSEEK_MOVE_04}: If there is no such place, @p move() shall
 *   return the error number for it, and the offset stays.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_MOVE_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_01}: If @p whence is @p{SEEK_SET}, @p move()
 *   shall call @p add_offset() once with 0 and @p{offset}.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_01}
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_02}: If @p whence is @p{SEEK_CUR}, @p move()
 *   shall call @p add_offset() once with the @p offset of @p file and
 *   @p{offset}.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_01}
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_03}: If @p whence is @p{SEEK_END}, @p move()
 *   shall call @p add_offset() once with the result of @p size_of() and
 *   @p{offset}.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_01}
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_04}: If @p whence is @p{SEEK_DATA} or
 *   @p{SEEK_HOLE}, @p move() shall call @p find_hole() once with the result of
 *   @p{size_of()}, @p offset and @p{whence}.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_02}
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_05}: If @p whence is none of these, @p move()
 *   shall return @p{EINVAL} without writing.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_03}
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_06}: If the result of this call is 0, @p move()
 *   shall set the @p offset of @p file to the place that it has stored, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_01, HLRQ_LIBC_LSEEK_MOVE_02}
 * - @llrid{LLRQ_LIBC_LSEEK_MOVE_07}: If the result of this call is not 0,
 *   @p move() shall return it without writing.
 *   @traced_from{HLRQ_LIBC_LSEEK_MOVE_04}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_LSEEK_MOVE_01}
 * 2. Depending on @p{whence}: @llrref{LLRQ_LIBC_LSEEK_MOVE_01},
 *    @llrref{LLRQ_LIBC_LSEEK_MOVE_02}, @llrref{LLRQ_LIBC_LSEEK_MOVE_03},
 *    @llrref{LLRQ_LIBC_LSEEK_MOVE_04}, @llrref{LLRQ_LIBC_LSEEK_MOVE_05}
 *    1. Case @p{SEEK_SET}: @llrref{LLRQ_LIBC_LSEEK_MOVE_01}
 *       1. Call @p add_offset() with the arguments @p 0, @p offset and the
 *          address of @p result, and store the result in @p error.
 *       2. Leave the switch.
 *    2. Case @p{SEEK_CUR}: @llrref{LLRQ_LIBC_LSEEK_MOVE_02}
 *       1. Call @p add_offset() with the arguments @p{file->offset}, @p offset
 *          and the address of @p result, and store the result in @p error.
 *       2. Leave the switch.
 *    3. Case @p{SEEK_END}: @llrref{LLRQ_LIBC_LSEEK_MOVE_03}
 *       1. Call @p add_offset() with the arguments @p{size_of(descriptor)},
 *          @p offset and the address of @p result, and store the result in
 *          @p error.
 *       2. Leave the switch.
 *    4. Case @p{SEEK_DATA} or @p{SEEK_HOLE}: @llrref{LLRQ_LIBC_LSEEK_MOVE_04}
 *       1. Call @p find_hole() with the arguments @p{size_of(descriptor)},
 *          @p offset, @p whence and the address of @p result, and store the
 *          result in @p error.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_LIBC_LSEEK_MOVE_05}
 *       1. Set @p error to @p{EINVAL}.
 *       2. Leave the switch.
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_LSEEK_MOVE_06}
 *    1. Set @p{file->offset} to @p result.
 * 4. Return @p error. @llrref{LLRQ_LIBC_LSEEK_MOVE_05},
 *    @llrref{LLRQ_LIBC_LSEEK_MOVE_06}, @llrref{LLRQ_LIBC_LSEEK_MOVE_07}
 *
 * @calls
 * - add_offset()
 * - size_of()
 * - find_hole()
 */
static int move(__libc_file_t *file, const __libc_descriptor_t *descriptor,
                off_t offset, int whence)
{
    off_t result = 0;
    int error;

    switch (whence) {
    case SEEK_SET:
        error = add_offset(0, offset, &result);
        break;
    case SEEK_CUR:
        error = add_offset(file->offset, offset, &result);
        break;
    case SEEK_END:
        error = add_offset(size_of(descriptor), offset, &result);
        break;
    case SEEK_DATA:
    case SEEK_HOLE:
        error = find_hole(size_of(descriptor), offset, whence, &result);
        break;
    default:
        error = EINVAL;
        break;
    }
    if (error == 0) {
        file->offset = result;
    }

    return error;
}

/**
 * @funcname lseek
 *
 * @description
 * Sets where the next read() or write() of an open file begins (POSIX). This
 * can be behind the end of the file: then the next write() fills the part
 * between both with zeros.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the file.}
 * @row{offset, off_t, [in] The offset.}
 * @row{whence, int, [in] What it counts from: SEEK_SET, SEEK_CUR or SEEK_END,
 *   or SEEK_DATA or SEEK_HOLE to look for data or a hole from it on.}
 * @endtable
 *
 * @return The new offset from the start of the file, or -1 with the error
 *         number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{file, __libc_file_t *, What the library knows of the file, or NULL if it
 *   is none}
 * @row{result, off_t, The number to return}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LSEEK_LSEEK_01}: If @p fildes is that of a file, and
 *   @p offset and @p whence give a place in it or behind it, @p lseek() shall
 *   set the offset of the file to this place and return it.
 *   @traced_from{SRQ_LIBC_FILE_013}
 *   @traces_to{LLRQ_LIBC_LSEEK_LSEEK_01}
 * - @hlrid{HLRQ_LIBC_LSEEK_LSEEK_02}: If they give none, @p lseek() shall set
 *   @p errno to the error number for the reason, leave the offset as it is and
 *   return -1: @p{EINVAL} for a place before the file or a wrong @p{whence},
 *   @p{EOVERFLOW} for one that is too far, and @p{ENXIO} if there is neither
 *   data nor a hole.
 *   @traced_from{SRQ_LIBC_FILE_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LSEEK_LSEEK_02}
 * - @hlrid{HLRQ_LIBC_LSEEK_LSEEK_03}: If @p fildes is not open, or is that of a
 *   message queue, @p lseek() shall set @p errno to @p{EBADF} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LSEEK_LSEEK_03}
 * - @hlrid{HLRQ_LIBC_LSEEK_LSEEK_04}: If @p fildes is that of the console, a
 *   socket or a shared memory object, @p lseek() shall set @p errno to
 *   @p{ESPIPE} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LSEEK_LSEEK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LSEEK_LSEEK_01}: If @p{__libc_file_begin()} does not
 *   return NULL for @p{fildes}, and @p move() returns 0 for the file, the
 *   descriptor, @p offset and @p{whence}, @p lseek() shall return the @p offset
 *   of the file after it has called @p{__libc_file_end()} once.
 *   @traced_from{HLRQ_LIBC_LSEEK_LSEEK_01}
 * - @llrid{LLRQ_LIBC_LSEEK_LSEEK_02}: If @p move() does not return 0,
 *   @p lseek() shall call @p{__libc_file_end()} once, then @p{__libc_result()}
 *   once with the result of @p{move()}, and return -1.
 *   @traced_from{HLRQ_LIBC_LSEEK_LSEEK_02}
 * - @llrid{LLRQ_LIBC_LSEEK_LSEEK_03}: If @p{__libc_file_begin()} returns NULL,
 *   @p lseek() shall call @p{__libc_result()} once with the result of
 *   @p{__libc_file_refuse()} for the descriptor and @p{ESPIPE}, and return -1.
 *   @traced_from{HLRQ_LIBC_LSEEK_LSEEK_03, HLRQ_LIBC_LSEEK_LSEEK_04}
 *
 * @design
 * 1. Call @p{__libc_file_begin()} with the arguments @p fildes and the address
 *    of @p descriptor, and store the result in @p file.
 *    @llrref{LLRQ_LIBC_LSEEK_LSEEK_01}, @llrref{LLRQ_LIBC_LSEEK_LSEEK_02},
 *    @llrref{LLRQ_LIBC_LSEEK_LSEEK_03}
 * 2. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_LSEEK_LSEEK_02},
 *    @llrref{LLRQ_LIBC_LSEEK_LSEEK_03}
 * 3. If @p file is NULL: @llrref{LLRQ_LIBC_LSEEK_LSEEK_03}
 *    1. Set @p error to @p{__libc_file_refuse(&descriptor, ESPIPE)}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_LSEEK_LSEEK_01},
 *    @llrref{LLRQ_LIBC_LSEEK_LSEEK_02}
 *    1. Set @p error to @p{move(file, &descriptor, offset, whence)}.
 *    2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_LSEEK_LSEEK_01}
 *       1. Set @p result to @p{file->offset}.
 *    3. Call @p{__libc_file_end()} with the argument @p{file}.
 * 5. Call @p{__libc_result()} with the argument @p{error}, and discard the
 *    result. @llrref{LLRQ_LIBC_LSEEK_LSEEK_02},
 *    @llrref{LLRQ_LIBC_LSEEK_LSEEK_03}
 * 6. Return @p result. @llrref{LLRQ_LIBC_LSEEK_LSEEK_01},
 *    @llrref{LLRQ_LIBC_LSEEK_LSEEK_02}, @llrref{LLRQ_LIBC_LSEEK_LSEEK_03}
 *
 * @calls
 * - `__libc_file_begin()`
 * - `__libc_file_refuse()`
 * - move()
 * - `__libc_file_end()`
 * - `__libc_result()`
 */
off_t lseek(int fildes, off_t offset, int whence)
{
    __libc_descriptor_t descriptor;
    __libc_file_t *file = __libc_file_begin(fildes, &descriptor);
    off_t result = -1;
    int error;

    if (file == NULL) {
        error = __libc_file_refuse(&descriptor, ESPIPE);
    } else {
        error = move(file, &descriptor, offset, whence);
        if (error == 0) {
            result = file->offset;
        }
        __libc_file_end(file);
    }
    (void) __libc_result(error);

    return result;
}
