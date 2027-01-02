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

// open() and creat() of libc.

/**
 * @file
 * open() and creat().
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
#include <core/syscall.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

_Static_assert((unsigned int) OPEN_MAX <= JET_FILES_OPEN_MAX,
               "the kernel has a place for each descriptor");

/**
 * @funcname kernel_flags
 *
 * @description
 * Makes the flags of the kernel of those of open(). With O_SEARCH, or O_EXEC,
 * which is the same, a file is neither open for reading nor for writing.
 *
 * @params
 * @table
 * @row{oflag, unsigned int, [in] The flags of open().}
 * @endtable
 *
 * @return The flags of jet_file_open().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{access_mode, const unsigned int, The access mode}
 * @row{flags, uint32_t, The flags to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_OPEN_KERNEL_FLAGS_01}: @p kernel_flags() shall return the
 *   flags with which the kernel opens a file as @p oflag wants: for reading,
 *   for writing, to create it, only if it is new, without its contents, and for
 *   writing at its end.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_KERNEL_FLAGS_01, LLRQ_LIBC_OPEN_KERNEL_FLAGS_02,
 *     LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_OPEN_KERNEL_FLAGS_01}: If and only if the access mode of
 *   @p oflag is @p{O_RDONLY} or @p{O_RDWR}, @p kernel_flags() shall set
 *   @p{JET_FILE_READ} in its result.
 *   @traced_from{HLRQ_LIBC_OPEN_KERNEL_FLAGS_01}
 * - @llrid{LLRQ_LIBC_OPEN_KERNEL_FLAGS_02}: If and only if the access mode of
 *   @p oflag is @p{O_WRONLY} or @p{O_RDWR}, @p kernel_flags() shall set
 *   @p{JET_FILE_WRITE} in its result.
 *   @traced_from{HLRQ_LIBC_OPEN_KERNEL_FLAGS_01}
 * - @llrid{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}: @p kernel_flags() shall set
 *   @p{JET_FILE_CREATE} in its result if and only if @p oflag has @p{O_CREAT},
 *   @p{JET_FILE_EXCLUSIVE} for @p{O_EXCL}, @p{JET_FILE_TRUNCATE} for
 *   @p{O_TRUNC} and @p{JET_FILE_APPEND} for @p{O_APPEND}.
 *   @traced_from{HLRQ_LIBC_OPEN_KERNEL_FLAGS_01}
 *
 * @design
 * 1. Set @p access_mode to @p{oflag & (unsigned int) O_ACCMODE}.
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_01},
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_02}
 * 2. Set @p flags to @p{0U}. @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_01},
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_02},
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 * 3. If @p access_mode is equal to @p{(unsigned int) O_RDONLY} or equal to
 *    @p{(unsigned int) O_RDWR}: @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_01}
 *    1. Set the bits @p{JET_FILE_READ} in @p flags.
 * 4. If @p access_mode is equal to @p{(unsigned int) O_WRONLY} or equal to
 *    @p{(unsigned int) O_RDWR}: @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_02}
 *    1. Set the bits @p{JET_FILE_WRITE} in @p flags.
 * 5. If @p{(oflag & (unsigned int) O_CREAT)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 *    1. Set the bits @p{JET_FILE_CREATE} in @p flags.
 * 6. If @p{(oflag & (unsigned int) O_EXCL)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 *    1. Set the bits @p{JET_FILE_EXCLUSIVE} in @p flags.
 * 7. If @p{(oflag & (unsigned int) O_TRUNC)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 *    1. Set the bits @p{JET_FILE_TRUNCATE} in @p flags.
 * 8. If @p{(oflag & (unsigned int) O_APPEND)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 *    1. Set the bits @p{JET_FILE_APPEND} in @p flags.
 * 9. Return @p flags. @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_01},
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_02},
 *    @llrref{LLRQ_LIBC_OPEN_KERNEL_FLAGS_03}
 *
 * @calls
 * None.
 */
static uint32_t kernel_flags(unsigned int oflag)
{
    const unsigned int access_mode = oflag & (unsigned int) O_ACCMODE;
    uint32_t flags = 0U;

    if ((access_mode == (unsigned int) O_RDONLY) ||
        (access_mode == (unsigned int) O_RDWR)) {
        flags |= JET_FILE_READ;
    }
    if ((access_mode == (unsigned int) O_WRONLY) ||
        (access_mode == (unsigned int) O_RDWR)) {
        flags |= JET_FILE_WRITE;
    }
    if ((oflag & (unsigned int) O_CREAT) != 0U) {
        flags |= JET_FILE_CREATE;
    }
    if ((oflag & (unsigned int) O_EXCL) != 0U) {
        flags |= JET_FILE_EXCLUSIVE;
    }
    if ((oflag & (unsigned int) O_TRUNC) != 0U) {
        flags |= JET_FILE_TRUNCATE;
    }
    if ((oflag & (unsigned int) O_APPEND) != 0U) {
        flags |= JET_FILE_APPEND;
    }

    return flags;
}

/**
 * @funcname open_file
 *
 * @description
 * Opens a file or a directory on a volume in the kernel. Only an open() that
 * removes the contents of a file changes the volume for longer than one step,
 * so only this one waits for other changes.
 *
 * @params
 * @table
 * @row{place, const __libc_path_t *, [in] Where its path leads to.}
 * @row{oflag, unsigned int, [in] The flags of open().}
 * @row{mode, mode_t, [in] The permissions of a new file, before those of
 *   umask() are taken away.}
 * @row{is_directory, bool, [in] Whether only a directory will do. Then oflag
 *   changes nothing.}
 * @row{id, uint32_t *, [out] The number of the open file in the kernel.}
 * @endtable
 *
 * @return 0; ENOTDIR if it is no directory; EACCES if it is opened for a search
 *         that isn't allowed; an error number of the kernel.
 *
 * @globals
 * @table
 * @row{__libc_change_section, msection_t, The critical section of what changes
 *   the volumes, and of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{flags, const uint32_t, The flags for the kernel}
 * @row{status, jet_file_status_t, What the kernel tells about the file}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_FILE_01}: If the kernel opens the file, it is a
 *   directory if it has to be, and the partition may search in it or execute it
 *   if @p oflag wants that, @p open_file() shall store the number of the open
 *   file at @p id and return 0.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_FILE_01, LLRQ_LIBC_OPEN_OPEN_FILE_02,
 *     LLRQ_LIBC_OPEN_OPEN_FILE_03}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_FILE_02}: If the file has to be a directory and
 *   is none, @p open_file() shall return @p{ENOTDIR} without an open file.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_FILE_04}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_FILE_03}: If @p oflag has @p{O_SEARCH}, and the
 *   permissions of the file do not allow that, @p open_file() shall return
 *   @p{EACCES} without an open file.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_FILE_05}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_FILE_04}: If the kernel does not open the file,
 *   @p open_file() shall return its error number.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_FILE_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_FILE_01}: @p open_file() shall call
 *   @p jet_file_open() once with the address of @p file at @p{place}, the
 *   result of @p kernel_flags() for @p{oflag} and that of
 *   @p{__libc_file_mode()} for @p{mode}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_FILE_01}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_FILE_02}: If and only if the flags for the
 *   kernel have @p{JET_FILE_TRUNCATE}, @p open_file() shall do this in the
 *   critical section @p{__libc_change_section}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_FILE_01}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_FILE_03}: If @p jet_file_open() returns 0,
 *   @p is_directory is false or the @p kind of the status is
 *   @p{JET_FILE_DIRECTORY}, and the access mode of @p oflag is not @p{O_SEARCH}
 *   or the @p mode of the status has @p{JET_FILE_MODE_SEARCH}, @p open_file()
 *   shall store the @p id of the status at @p id and return 0.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_FILE_01}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_FILE_04}: If @p jet_file_open() returns 0,
 *   @p is_directory is true, and the @p kind of the status is not
 *   @p{JET_FILE_DIRECTORY}, @p open_file() shall call @p jet_file_close() once
 *   with its @p id and return @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_FILE_02}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_FILE_05}: If @p jet_file_open() returns 0, the
 *   file is a directory if it has to be, the access mode of @p oflag is
 *   @p{O_SEARCH}, and the @p mode of the status has not
 *   @p{JET_FILE_MODE_SEARCH}, @p open_file() shall call @p jet_file_close()
 *   once with its @p id and return @p{EACCES}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_FILE_03}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_FILE_06}: If @p jet_file_open() does not return
 *   0, @p open_file() shall return its result.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_FILE_04}
 *
 * @design
 * 1. Set @p flags to @p{kernel_flags(oflag)}.
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_01}, @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_02}
 * 2. If @p{(flags & JET_FILE_TRUNCATE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_02}
 *    1. Call @p msection_enter() with the address of @p{__libc_change_section}.
 * 3. Call @p jet_file_open() with the arguments the address of @p{place->file},
 *    @p{flags}, @p{__libc_file_mode(mode)} and the address of @p status, and
 *    store the result in @p error. @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_01},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_06}
 * 4. If @p{(flags & JET_FILE_TRUNCATE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_02}
 *    1. Call @p msection_leave() with the address of @p{__libc_change_section}.
 * 5. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_03},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_04}, @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_05}
 *    1. If @p is_directory is true and @p{status.kind} is not equal to
 *       @p{JET_FILE_DIRECTORY}: @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_04}
 *       1. Set @p error to @p{ENOTDIR}.
 *    2. Otherwise, if @p{(oflag & (unsigned int) O_ACCMODE)} is equal to
 *       @p{(unsigned int) O_SEARCH} and
 *       @p{(status.mode & JET_FILE_MODE_SEARCH)} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_05}
 *       1. Set @p error to @p{EACCES}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_03}
 *       1. Set @p{*id} to @p status.id.
 *    4. If @p error is not equal to @p 0: @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_04},
 *       @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_05}
 *       1. Call @p jet_file_close() with the argument @p{status.id}, and
 *          discard the result.
 * 6. Return @p error. @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_03},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_04},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_05}, @llrref{LLRQ_LIBC_OPEN_OPEN_FILE_06}
 *
 * @calls
 * - kernel_flags()
 * - msection_enter()
 * - jet_file_open()
 * - `__libc_file_mode()`
 * - msection_leave()
 * - jet_file_close()
 */
static int open_file(const __libc_path_t *place, unsigned int oflag,
                     mode_t mode, bool is_directory, uint32_t *id)
{
    const uint32_t flags = kernel_flags(oflag);
    jet_file_status_t status;
    int error;

    if ((flags & JET_FILE_TRUNCATE) != 0U) {
        msection_enter(&__libc_change_section);
    }
    error = jet_file_open(&place->file, flags, __libc_file_mode(mode), &status);
    if ((flags & JET_FILE_TRUNCATE) != 0U) {
        msection_leave(&__libc_change_section);
    }
    if (error == 0) {
        if (is_directory && (status.kind != JET_FILE_DIRECTORY)) {
            error = ENOTDIR;
        } else if (((oflag & (unsigned int) O_ACCMODE) ==
                    (unsigned int) O_SEARCH) &&
                   ((status.mode & JET_FILE_MODE_SEARCH) == 0U)) {
            error = EACCES;
        } else {
            *id = status.id;
        }
        if (error != 0) {
            (void) jet_file_close(status.id);
        }
    }

    return error;
}

/**
 * @funcname open_place
 *
 * @description
 * Opens what a path leads to, and gives it a descriptor. The descriptor is
 * taken first: if none is free, no file is created. The library opens the root
 * directory itself.
 *
 * @params
 * @table
 * @row{place, const __libc_path_t *, [in] Where the path leads to: the root
 *   directory, or into a volume.}
 * @row{oflag, unsigned int, [in] The flags of open().}
 * @row{mode, mode_t, [in] The permissions of a new file, before those of
 *   umask() are taken away.}
 * @row{is_directory, bool, [in] Whether only a directory will do.}
 * @row{fildes, int *, [out] The descriptor.}
 * @endtable
 *
 * @return 0; EMFILE if no descriptor is free; an error number of open_file().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What the descriptor refers to}
 * @row{number, const int, The descriptor}
 * @row{device, dev_t, The device of the file}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_PLACE_01}: If a descriptor is free, and the path
 *   leads to the root directory, @p open_place() shall let the lowest free
 *   descriptor refer to it, store the descriptor at @p fildes and return 0.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_FILE_008, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_PLACE_01, LLRQ_LIBC_OPEN_OPEN_PLACE_03}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_PLACE_02}: If a descriptor is free, and the file
 *   in the volume can be opened, @p open_place() shall let the lowest free
 *   descriptor refer to it, store the descriptor at @p fildes and return 0.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_PLACE_02, LLRQ_LIBC_OPEN_OPEN_PLACE_03}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_PLACE_03}: If no descriptor is free,
 *   @p open_place() shall return @p{EMFILE} without opening or creating a file.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_PLACE_04}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_PLACE_04}: If the file cannot be opened,
 *   @p open_place() shall return the error number for it, and the descriptor is
 *   free again.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_PLACE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_PLACE_01}: If the result of
 *   @p{__libc_file_reserve()} is not negative, and @p path at @p place is
 *   empty, @p open_place() shall call @p{__libc_file_set()} once with this
 *   result, a descriptor of the @p type @p{DESCRIPTOR_ROOT} and
 *   @p{DEVICE_ROOT}, without calling @p{open_file()}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_PLACE_01}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_PLACE_02}: If the result of
 *   @p{__libc_file_reserve()} is not negative, @p path at @p place is not
 *   empty, and @p open_file() returns 0, @p open_place() shall call
 *   @p{__libc_file_set()} once with this result, a descriptor of the @p type
 *   @p{DESCRIPTOR_FILE}, with the number that @p open_file() has stored in
 *   @p object and true in @p may_write if the flags for the kernel have
 *   @p{JET_FILE_WRITE}, and the number of the volume plus @p{DEVICE_VOLUMES}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_PLACE_02}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_PLACE_03}: In both cases, @p open_place() shall
 *   store the result of @p{__libc_file_reserve()} at @p fildes and return 0.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_PLACE_01, HLRQ_LIBC_OPEN_OPEN_PLACE_02}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_PLACE_04}: If the result of
 *   @p{__libc_file_reserve()} is negative, @p open_place() shall return
 *   @p{EMFILE} without another call.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_PLACE_03}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_PLACE_05}: If @p open_file() does not return 0,
 *   @p open_place() shall call @p{__libc_file_set()} once with the result of
 *   @p{__libc_file_reserve()} and a descriptor of the @p type
 *   @p{DESCRIPTOR_FREE}, and return the result of @p{open_file()}.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_PLACE_04}
 *
 * @design
 * 1. Set @p descriptor to a descriptor with the @p type @p{DESCRIPTOR_FREE}, in
 *    @p may_write whether @p{(kernel_flags(oflag) & JET_FILE_WRITE)} is not
 *    equal to @p{0U}, and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_02},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_05}
 * 2. Set @p number to @p{__libc_file_reserve()}.
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_01},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_02},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_04}
 * 3. Set @p device to @p{DEVICE_ROOT}. @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_01}
 * 4. Set @p error to @p 0. @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_01}
 * 5. If @p number is less than @p{0}: @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_04}
 *    1. Set @p error to @p{EMFILE}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_01},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_02},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_05}
 *    1. If @p{place->path[0]} is equal to @p{'\0'}:
 *       @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_01}
 *       1. Set @p{descriptor.type} to @p{DESCRIPTOR_ROOT}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_02},
 *       @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_05}
 *       1. Call @p open_file() with the arguments @p place, @p oflag, @p mode,
 *          @p is_directory and the address of @p{descriptor.object}, and store
 *          the result in @p error.
 *       2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_02}
 *          1. Set @p{descriptor.type} to @p{DESCRIPTOR_FILE}.
 *          2. Set @p device to @p{DEVICE_VOLUMES + place->file.volume}.
 *    3. Call @p{__libc_file_set()} with the arguments @p{number}, @p descriptor
 *       and @p{device}.
 * 7. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_03}
 *    1. Set @p{*fildes} to @p number.
 * 8. Return @p error. @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_03},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_04},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_PLACE_05}
 *
 * @calls
 * - kernel_flags()
 * - `__libc_file_reserve()`
 * - open_file()
 * - `__libc_file_set()`
 */
static int open_place(const __libc_path_t *place, unsigned int oflag,
                      mode_t mode, bool is_directory, int *fildes)
{
    __libc_descriptor_t descriptor = {
        .type = DESCRIPTOR_FREE,
        .may_write = (kernel_flags(oflag) & JET_FILE_WRITE) != 0U,
        .object = 0U
    };
    const int number = __libc_file_reserve();
    dev_t device = DEVICE_ROOT;
    int error = 0;

    if (number < 0) {
        error = EMFILE;
    } else {
        if (place->path[0] == '\0') {
            descriptor.type = DESCRIPTOR_ROOT;
        } else {
            error = open_file(place, oflag, mode, is_directory,
                              &descriptor.object);
            if (error == 0) {
                descriptor.type = DESCRIPTOR_FILE;
                device = DEVICE_VOLUMES + place->file.volume;
            }
        }
        __libc_file_set(number, descriptor, device);
    }
    if (error == 0) {
        *fildes = number;
    }

    return error;
}

/**
 * @funcname __libc_file_open
 *
 * @description
 * Opens a file as open() does, for open(), creat() and opendir().
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the file.}
 * @row{oflag, unsigned int, [in] The flags of open().}
 * @row{mode, mode_t, [in] The permissions of a new file, before those of
 *   umask() are taken away.}
 * @row{fildes, int *, [out] The descriptor.}
 * @endtable
 *
 * @return 0, or the error number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{changes, const uint32_t, The flags for the kernel with which no
 *   directory can be opened}
 * @row{errors, __libc_path_errors_t, The error numbers for a path that leads
 *   into no volume}
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{error, int, The error number, or 0}
 * @row{is_directory, const bool, Whether only a directory will do}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01}: If @p oflag has only flags of
 *   the standard, and @p path leads to something that can be opened with them,
 *   or to nothing and can be created, @p{__libc_file_open()} shall open or
 *   create it, store its descriptor at @p fildes and return 0.
 *   @traced_from{SRQ_LIBC_FILE_008, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01,
 *     LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02}
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02}: If @p oflag has a flag that the
 *   library does not know, @p{__libc_file_open()} shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03}
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03}: If the path leads to a
 *   directory, and @p oflag wants to write to it, to create it or to remove its
 *   contents, @p{__libc_file_open()} shall return @p{EISDIR}.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04,
 *     LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04}: If a path that ends with a
 *   slash, or one for @p{O_DIRECTORY}, leads to something else than a
 *   directory, @p{__libc_file_open()} shall return @p{ENOTDIR}, and the file
 *   stays as it is.
 *   @traced_from{SRQ_LIBC_FILE_008, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02,
 *     LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05}: If the file would have to be
 *   created in the root directory, or is on a volume that the partition may
 *   only read and @p oflag would change it, @p{__libc_file_open()} shall return
 *   @p{EROFS}.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05,
 *     LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}: If the file is not there and is
 *   not to be created, or its directory is not there, @p{__libc_file_open()}
 *   shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05,
 *     LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 * - @hlrid{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}: If the file cannot be opened
 *   for another reason, @p{__libc_file_open()} shall return the error number
 *   for this reason.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01}: If @p oflag has no bit but
 *   those of @p{OPEN_FLAGS}, @p{__libc_file_open()} shall call
 *   @p{__libc_path_take()} once with @p{path} and return its result if it is
 *   not 0.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01}
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02}: If @p{__libc_path_take()}
 *   returns 0, and the path ends with a name and @p oflag has not
 *   @p{O_DIRECTORY}, or the flags for the kernel have none of
 *   @p{JET_FILE_WRITE}, @p{JET_FILE_CREATE} and @p{JET_FILE_TRUNCATE},
 *   @p{__libc_file_open()} shall call @p open_place() once with @p{oflag},
 *   @p{mode}, and in @p is_directory whether the path ends with something else
 *   than a name or @p oflag has @p{O_DIRECTORY}.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01,
 *     HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04}
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03}: If @p oflag has a bit that
 *   @p{OPEN_FLAGS} has not, @p{__libc_file_open()} shall return @p{EINVAL}
 *   without another call than that of @p{kernel_flags()}.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02}
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04}: The @p root of the errors for
 *   @p{__libc_path_take()} shall be @p{EISDIR} if the flags for the kernel have
 *   @p{JET_FILE_WRITE}, @p{JET_FILE_CREATE} or @p{JET_FILE_TRUNCATE}, and 0 if
 *   they have none of them.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03}
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05}: The @p missing of the errors
 *   for @p{__libc_path_take()} shall be @p{EROFS} if the flags for the kernel
 *   have @p{JET_FILE_CREATE}, and @p{ENOENT} if they have not.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05,
 *     HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}: If @p{__libc_path_take()}
 *   returns 0, the path ends with something else than a name or @p oflag has
 *   @p{O_DIRECTORY}, and the flags for the kernel have @p{JET_FILE_WRITE},
 *   @p{JET_FILE_CREATE} or @p{JET_FILE_TRUNCATE}, @p{__libc_file_open()} shall
 *   return the result of @p{__libc_path_refuse()} for @p{EISDIR} without
 *   calling @p{open_place()}.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03,
 *     HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04}
 * - @llrid{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}: After @p{open_place()},
 *   @p{__libc_file_open()} shall return the result of @p{__libc_path_error()}
 *   for that of @p{open_place()}, with true in @p is_new if the flags for the
 *   kernel have @p{JET_FILE_CREATE}.
 *   @traced_from{HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05,
 *     HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06, HLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 *
 * @design
 * 1. Set @p changes to @p{kernel_flags(oflag) & (JET_FILE_WRITE |
 *    JET_FILE_CREATE | JET_FILE_TRUNCATE)}.
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}
 * 2. Set @p errors to @p{{ .root = 0, .missing = ENOENT }}.
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05}
 * 3. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03}
 * 4. If @p changes is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_04}
 *    1. Set @p{errors.root} to @p{EISDIR}.
 * 5. If @p{(changes & JET_FILE_CREATE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_05}
 *    1. Set @p{errors.missing} to @p{EROFS}.
 * 6. If @p{(oflag & ~OPEN_FLAGS)} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01}
 *    1. Call @p{__libc_path_take()} with the arguments @p path and the
 *       addresses of @p errors and @p{place}, and store the result in @p error.
 * 7. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 *    1. Set @p is_directory to whether @p{place.end} is not equal to
 *       @p{PATH_ENDS_NAME} or @p{(oflag & (unsigned int) O_DIRECTORY)} is not
 *       equal to @p{0U}. @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02},
 *       @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}
 *    2. If @p is_directory is true and @p changes is not equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06}
 *       1. Set @p error to @p{__libc_path_refuse(&place, EISDIR)}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02},
 *       @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 *       1. Set @p error to
 *          @p{open_place(&place, oflag, mode, is_directory, fildes)}.
 *          @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_02}
 *       2. Set @p error to @p{__libc_path_error(&place, (changes &
 *          JET_FILE_CREATE) != 0U, error)}.
 *          @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 * 8. Return @p error. @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_01},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_03},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_06},
 *    @llrref{LLRQ_LIBC_OPEN___LIBC_FILE_OPEN_07}
 *
 * @calls
 * - kernel_flags()
 * - `__libc_path_take()`
 * - `__libc_path_refuse()`
 * - open_place()
 * - `__libc_path_error()`
 */
int __libc_file_open(const char *path, unsigned int oflag, mode_t mode,
                     int *fildes)
{
    // A directory can't be opened with these.
    const uint32_t changes =
        kernel_flags(oflag) & (JET_FILE_WRITE | JET_FILE_CREATE |
                               JET_FILE_TRUNCATE);
    __libc_path_errors_t errors = { .root = 0, .missing = ENOENT };
    __libc_path_t place;
    int error = EINVAL;

    if (changes != 0U) {
        errors.root = EISDIR;
    }
    if ((changes & JET_FILE_CREATE) != 0U) {
        // Nobody can create a file in the root directory.
        errors.missing = EROFS;
    }
    if ((oflag & ~OPEN_FLAGS) == 0U) {
        error = __libc_path_take(path, &errors, &place);
    }
    if (error == 0) {
        const bool is_directory =
            (place.end != PATH_ENDS_NAME) ||
            ((oflag & (unsigned int) O_DIRECTORY) != 0U);

        if (is_directory && (changes != 0U)) {
            error = __libc_path_refuse(&place, EISDIR);
        } else {
            error = open_place(&place, oflag, mode, is_directory, fildes);
            error = __libc_path_error(&place,
                                      (changes & JET_FILE_CREATE) != 0U, error);
        }
    }

    return error;
}

/**
 * @funcname open
 *
 * @description
 * Opens a file or a directory (POSIX), or creates a file. What is written is
 * always where it stays, and a partition has no terminal and no other program:
 * so the flags for these (O_SYNC, O_NOCTTY, O_CLOEXEC, ...) do nothing.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the file.}
 * @row{oflag, int, [in] How: one of O_RDONLY, O_WRONLY, O_RDWR and O_SEARCH,
 *   and other flags.}
 * @row{..., ..., [in] With O_CREAT: the permissions of a new file, a mode_t.}
 * @endtable
 *
 * @return The descriptor, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, const unsigned int, The flags}
 * @row{mode, mode_t, The permissions of a new file}
 * @row{fildes, int, The descriptor}
 * @row{args, va_list, The arguments behind oflag}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_01}: If @p path leads to a file or directory
 *   that can be opened as @p oflag says, @p open() shall return a descriptor
 *   for it, whose offset is 0.
 *   @traced_from{SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_01, LLRQ_LIBC_OPEN_OPEN_02,
 *     LLRQ_LIBC_OPEN_OPEN_03}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_02}: If @p oflag has @p{O_CREAT}, and @p path
 *   leads to nothing, @p open() shall create a file there, with the permissions
 *   of its third argument but those that @p umask() has taken away, and return
 *   a descriptor for it.
 *   @traced_from{SRQ_LIBC_FILE_008, SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_02, LLRQ_LIBC_OPEN_OPEN_03}
 * - @hlrid{HLRQ_LIBC_OPEN_OPEN_03}: If the file can neither be opened nor
 *   created so, @p open() shall set @p errno to the error number for the reason
 *   and return -1.
 *   @traced_from{SRQ_LIBC_FILE_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_OPEN_OPEN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_01}: If @p oflag has not @p{O_CREAT}, @p open()
 *   shall call @p{__libc_file_open()} once with @p{path}, @p oflag and 0 as the
 *   permissions.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_01}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_02}: If @p oflag has @p{O_CREAT}, @p open()
 *   shall call @p{__libc_file_open()} once with @p{path}, @p oflag and its
 *   third argument as the permissions.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_01, HLRQ_LIBC_OPEN_OPEN_02}
 * - @llrid{LLRQ_LIBC_OPEN_OPEN_03}: @p open() shall call @p{__libc_result()}
 *   once with the result of @p{__libc_file_open()}, and return the descriptor
 *   that this one has stored, or -1 if it has stored none.
 *   @traced_from{HLRQ_LIBC_OPEN_OPEN_01, HLRQ_LIBC_OPEN_OPEN_02,
 *     HLRQ_LIBC_OPEN_OPEN_03}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) oflag}. @llrref{LLRQ_LIBC_OPEN_OPEN_01},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_02}
 * 2. Set @p mode to @p{0U}. @llrref{LLRQ_LIBC_OPEN_OPEN_01}
 * 3. Set @p fildes to @p{-1}. @llrref{LLRQ_LIBC_OPEN_OPEN_03}
 * 4. If @p{(flags & (unsigned int) O_CREAT)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_02}
 *    1. Start the variable arguments @p args after @p oflag.
 *    2. Set @p mode to the next variable argument of type @p{mode_t}.
 *    3. End the variable arguments @p args.
 * 5. Call @p{__libc_file_open()} with the arguments @p path, @p flags, @p mode
 *    and the address of @p fildes, and @p{__libc_result()} with its result, and
 *    discard the result. @llrref{LLRQ_LIBC_OPEN_OPEN_01},
 *    @llrref{LLRQ_LIBC_OPEN_OPEN_02}, @llrref{LLRQ_LIBC_OPEN_OPEN_03}
 * 6. Return @p fildes. @llrref{LLRQ_LIBC_OPEN_OPEN_03}
 *
 * @calls
 * - `__libc_result()`
 * - `__libc_file_open()`
 */
/*
	MISRA C:2025 Rule 17.1 deviation: the mode is there only if the flags
	have O_CREAT, as the standard has it.
*/
int open(const char *path, int oflag, ...)
{
    const unsigned int flags = (unsigned int) oflag;
    mode_t mode = 0U;
    int fildes = -1;

    if ((flags & (unsigned int) O_CREAT) != 0U) {
        va_list args;

        va_start(args, oflag);
        mode = va_arg(args, mode_t);
        va_end(args);
    }
    (void) __libc_result(__libc_file_open(path, flags, mode, &fildes));

    return fildes;
}

/**
 * @funcname creat
 *
 * @description
 * Creates a file, or removes the contents of one that is there, and opens it
 * for writing (POSIX).
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the file.}
 * @row{mode, mode_t, [in] The permissions of a new file.}
 * @endtable
 *
 * @return The descriptor, or -1 with the error number in errno.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, const unsigned int, The flags of open()}
 * @row{fildes, int, The descriptor}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_OPEN_CREAT_01}: If the file @p path can be created, or
 *   opened for writing, @p creat() shall return a descriptor for writing to it,
 *   and the file is empty.
 *   @traced_from{SRQ_LIBC_FILE_009}
 *   @traces_to{LLRQ_LIBC_OPEN_CREAT_01}
 * - @hlrid{HLRQ_LIBC_OPEN_CREAT_02}: If that is not possible, @p creat() shall
 *   set @p errno to the error number for the reason and return -1.
 *   @traced_from{SRQ_LIBC_FILE_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_OPEN_CREAT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_OPEN_CREAT_01}: @p creat() shall call
 *   @p{__libc_file_open()} once with @p{path}, the flags @p{O_WRONLY},
 *   @p{O_CREAT} and @p{O_TRUNC}, and @p{mode}, call @p{__libc_result()} once
 *   with its result, and return the descriptor that it has stored, or -1 if it
 *   has stored none.
 *   @traced_from{HLRQ_LIBC_OPEN_CREAT_01, HLRQ_LIBC_OPEN_CREAT_02}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) O_WRONLY | (unsigned int) O_CREAT |
 *    (unsigned int) O_TRUNC}. @llrref{LLRQ_LIBC_OPEN_CREAT_01}
 * 2. Set @p fildes to @p{-1}. @llrref{LLRQ_LIBC_OPEN_CREAT_01}
 * 3. Call @p{__libc_file_open()} with the arguments @p path, @p flags, @p mode
 *    and the address of @p fildes, and @p{__libc_result()} with its result, and
 *    discard the result. @llrref{LLRQ_LIBC_OPEN_CREAT_01}
 * 4. Return @p fildes. @llrref{LLRQ_LIBC_OPEN_CREAT_01}
 *
 * @calls
 * - `__libc_result()`
 * - `__libc_file_open()`
 */
int creat(const char *path, mode_t mode)
{
    const unsigned int flags = (unsigned int) O_WRONLY |
                               (unsigned int) O_CREAT | (unsigned int) O_TRUNC;
    int fildes = -1;

    (void) __libc_result(__libc_file_open(path, flags, mode, &fildes));

    return fildes;
}
