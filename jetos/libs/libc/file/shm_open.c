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
 * Modified by Kirill Brazhnikov, 2027-01-02: umask() counts for the permissions
 * of a new object. make_block_name() was __libc_shm_name(), as stat() used it,
 * too.
 */

// shm_open() of libc.

/**
 * @file
 * shm_open().
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <core/syscall.h>
#include <msection.h>
#include <uapi/types.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname make_block_name
 *
 * @description
 * Makes the name of a memory block of the name of a shared memory object:
 * without its slash, and with zeros behind it up to MAX_NAME_LENGTH characters.
 * A name that is too long for a block becomes an empty one, which no block has.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name of the object.}
 * @row{block, char[], [out] The name of the block, MAX_NAME_LENGTH characters.}
 * @endtable
 *
 * @return 0; ENAMETOOLONG for a name of 256 characters or more; EINVAL for one
 *         that does not begin with a slash.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{length, const size_t, The length of the name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01}: If @p name begins with a
 *   slash and has at most 30 characters behind it, @p make_block_name() shall
 *   store these characters at @p{block}, with zeros behind them up to 30
 *   characters, and return 0.
 *   @traced_from{SRQ_LIBC_FILE_001}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01,
 *     LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02}: If @p name begins with a
 *   slash, has more than 30 characters behind it and less than 256 in all,
 *   @p make_block_name() shall store 30 zeros at @p block and return 0.
 *   @traced_from{SRQ_LIBC_FILE_001}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01,
 *     LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_05}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_03}: If @p name has 256
 *   characters or more, @p make_block_name() shall return @p{ENAMETOOLONG}.
 *   @traced_from{SRQ_LIBC_FILE_001}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04}: If @p name has less than 256
 *   characters and does not begin with a slash, @p make_block_name() shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_001}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01}: @p make_block_name() shall
 *   first set the @p{MAX_NAME_LENGTH} characters at @p block to 0.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01,
 *     HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02}: If the length of @p name is
 *   not less than @p{_POSIX_PATH_MAX}, @p make_block_name() shall return
 *   @p{ENAMETOOLONG}.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_03}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_03}: If the length of @p name is
 *   less than @p{_POSIX_PATH_MAX} and its first character is not a slash,
 *   @p make_block_name() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04}: If the length of @p name is
 *   less than @p{_POSIX_PATH_MAX} and not greater than @p{MAX_NAME_LENGTH} plus
 *   1, and its first character is a slash, @p make_block_name() shall copy the
 *   characters behind the slash to @p block and return 0.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_05}: If the length of @p name is
 *   less than @p{_POSIX_PATH_MAX} and greater than @p{MAX_NAME_LENGTH} plus 1,
 *   and its first character is a slash, @p make_block_name() shall return 0
 *   and leave the zeros at @p{block}.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02}
 *
 * @design
 * 1. Set @p length to @p{strlen(name)}.
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_05}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_05}
 * 3. Call @p memset() with the arguments @p block, @p 0 and
 *    @p{MAX_NAME_LENGTH}, and discard the result.
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_01}
 * 4. If @p length is greater than or equal to @p{(size_t) _POSIX_PATH_MAX}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02}
 *    1. Set @p error to @p{ENAMETOOLONG}.
 * 5. Otherwise, if @p{name[0]} is not equal to @p{'/'}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_03}
 *    1. Set @p error to @p{EINVAL}.
 * 6. Otherwise, if @p length is less than or equal to
 *    @p{((size_t) MAX_NAME_LENGTH + 1U)}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_05}
 *    1. Call @p memcpy() with the arguments @p block, the address of
 *       @p{name[1]} and @p{length - 1U}, and discard the result.
 *       @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04}
 * 7. Return @p error. @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_02},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_03},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_MAKE_BLOCK_NAME_05}
 *
 * @calls
 * - strlen()
 * - memset()
 * - memcpy()
 */
static int make_block_name(const char *name, char block[MAX_NAME_LENGTH])
{
    const size_t length = strlen(name);
    int error = 0;

    (void) memset(block, 0, MAX_NAME_LENGTH);
    if (length >= (size_t) _POSIX_PATH_MAX) {
        error = ENAMETOOLONG;
    } else if (name[0] != '/') {
        error = EINVAL;
    } else if (length <= ((size_t) MAX_NAME_LENGTH + 1U)) {
        (void) memcpy(block, &name[1], length - 1U);
    } else {
        // No block has such a long name.
    }

    return error;
}

/**
 * @funcname flags_of
 *
 * @description
 * Makes the flags of jet_shm_open() of those of shm_open().
 *
 * @params
 * @table
 * @row{oflag, unsigned int, [in] The flags of shm_open().}
 * @endtable
 *
 * @return The flags of jet_shm_open().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, uint32_t, The flags}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}: @p flags_of() shall return the
 *   flags with which the kernel opens an object as @p oflag says.
 *   @traced_from{SRQ_LIBC_FILE_001}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}: @p flags_of() shall return a number
 *   with the bits @p{JET_SHM_WRITE} if the access mode of @p oflag is
 *   @p{O_RDWR}, @p{JET_SHM_CREATE} if it has @p{O_CREAT}, @p{JET_SHM_EXCLUSIVE}
 *   if it has @p{O_EXCL} and @p{JET_SHM_TRUNCATE} if it has @p{O_TRUNC}, and no
 *   other bits.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *
 * @design
 * 1. Set @p flags to @p{0U}. @llrref{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 * 2. If @p{(oflag & (unsigned int) O_ACCMODE)} is equal to
 *    @p{(unsigned int) O_RDWR}: @llrref{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *    1. Set the bits @p{JET_SHM_WRITE} in @p flags.
 * 3. If @p{(oflag & (unsigned int) O_CREAT)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *    1. Set the bits @p{JET_SHM_CREATE} in @p flags.
 * 4. If @p{(oflag & (unsigned int) O_EXCL)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *    1. Set the bits @p{JET_SHM_EXCLUSIVE} in @p flags.
 * 5. If @p{(oflag & (unsigned int) O_TRUNC)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *    1. Set the bits @p{JET_SHM_TRUNCATE} in @p flags.
 * 6. Return @p flags. @llrref{LLRQ_LIBC_SHM_OPEN_FLAGS_OF_01}
 *
 * @calls
 * None.
 */
static uint32_t flags_of(unsigned int oflag)
{
    uint32_t flags = 0U;

    if ((oflag & (unsigned int) O_ACCMODE) == (unsigned int) O_RDWR) {
        flags |= JET_SHM_WRITE;
    }
    if ((oflag & (unsigned int) O_CREAT) != 0U) {
        flags |= JET_SHM_CREATE;
    }
    if ((oflag & (unsigned int) O_EXCL) != 0U) {
        flags |= JET_SHM_EXCLUSIVE;
    }
    if ((oflag & (unsigned int) O_TRUNC) != 0U) {
        flags |= JET_SHM_TRUNCATE;
    }

    return flags;
}

/**
 * @funcname shm_open
 *
 * @description
 * Opens a shared memory object (POSIX): a memory block of the configuration of
 * the type DATA, whose name is that of the object without its slash. The object
 * exists from the first call with O_CREAT until the module stops.
 *
 * All partitions are the same user, so of the permissions of an object only
 * those of the user count.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name of the object, which begins with a
 *   slash.}
 * @row{oflag, int, [in] O_RDONLY or O_RDWR, and perhaps O_CREAT, O_EXCL and
 *   O_TRUNC.}
 * @row{mode, mode_t, [in] The permissions of a new object, before those of
 *   umask() are taken away.}
 * @endtable
 *
 * @return The descriptor, or -1 with the error number in errno: ENAMETOOLONG,
 *         EINVAL, EMFILE, ENOENT, EACCES, EEXIST or EBUSY.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{access_mode, const unsigned int, The access mode}
 * @row{block, char[], The name of the memory block}
 * @row{descriptor, const __libc_descriptor_t, What the descriptor refers to}
 * @row{error, int, The error number, or 0}
 * @row{fildes, int, The descriptor}
 * @row{status, jet_shm_status_t, What the kernel tells about the object}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_01}: If the partition may open the
 *   object @p name as @p oflag says, or create it, @p shm_open() shall do so
 *   and return the lowest descriptor that was free.
 *   @traced_from{SRQ_LIBC_FILE_001, SRQ_LIBC_FILE_005}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03, LLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_02}: If @p name has 256 characters or
 *   more, @p shm_open() shall set @p errno to @p{ENAMETOOLONG} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}: If @p name does not begin with a
 *   slash, or the access mode of @p oflag is neither @p{O_RDONLY} nor
 *   @p{O_RDWR}, @p shm_open() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_FILE_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01, LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_04}: If no descriptor is free,
 *   @p shm_open() shall set @p errno to @p{EMFILE} and return -1 without
 *   creating an object.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}: If the kernel refuses to open or to
 *   create the object, @p shm_open() shall store its error number (@p{ENOENT},
 *   @p{EACCES}, @p{EEXIST} or @p{EBUSY}) in @p errno and return -1, and no
 *   descriptor is used.
 *   @traced_from{SRQ_LIBC_FILE_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}
 * - @hlrid{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}: If @p shm_open() creates the
 *   object, it shall give it the permissions of @p mode but those that
 *   @p umask() has taken away.
 *   @traced_from{SRQ_LIBC_FILE_001, SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01}: If @p make_block_name() does not
 *   return 0 for @p{name}, and the access mode of @p oflag (its bits
 *   @p{O_ACCMODE}) is @p{O_RDONLY} or @p{O_RDWR}, @p shm_open() shall return
 *   the result of @p{__libc_result()} for this error without a syscall.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_02,
 *     HLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02}: If the access mode of @p oflag is
 *   neither @p{O_RDONLY} nor @p{O_RDWR}, @p shm_open() shall return the result
 *   of @p{__libc_result()} for @p{EINVAL} without a syscall.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}: If the name and the access mode are
 *   right, @p{__libc_descriptor_find()} returns a number that is not negative,
 *   and @p jet_shm_open() returns 0 for the name of the block, the result of
 *   @p flags_of() for @p{oflag}, that of @p{__libc_file_mode()} for @p mode and
 *   the address of a status, @p shm_open() shall call
 *   @p{__libc_descriptor_set()} once with this number and a descriptor with the
 *   @p type @p{DESCRIPTOR_SHM}, true in @p may_write if and only if the access
 *   mode is @p{O_RDWR}, and the @p id of the status as its @p{object}, and
 *   return the number.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_01,
 *     HLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04}: If the name and the access mode are
 *   right and @p{__libc_descriptor_find()} returns a negative number,
 *   @p shm_open() shall return the result of @p{__libc_result()} for @p{EMFILE}
 *   without calling @p jet_shm_open().
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_04}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}: If @p jet_shm_open() does not
 *   return 0, @p shm_open() shall return the result of @p{__libc_result()} for
 *   its result without calling @p{__libc_descriptor_set()}.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}
 * - @llrid{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}: @p shm_open() shall find the
 *   descriptor, open the object and set the descriptor between one call of
 *   @p msection_enter() and one of @p msection_leave() with
 *   @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SHM_OPEN_SHM_OPEN_01}
 *
 * @design
 * 1. Set @p access_mode to @p{(unsigned int) oflag & (unsigned int) O_ACCMODE}.
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}
 * 2. Set @p error to @p{make_block_name(name, block)}.
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01}
 * 3. Set @p fildes to @p{-1}. @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02}
 * 4. If @p access_mode is not equal to @p{(unsigned int) O_RDONLY} and not
 *    equal to @p{(unsigned int) O_RDWR}:
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02}
 *    1. Set @p error to @p{EINVAL}.
 * 5. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_05},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}
 *    2. Set @p fildes to @p{__libc_descriptor_find()}.
 *       @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03},
 *       @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04}
 *    3. If @p fildes is less than @p{0}:
 *       @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04}
 *       1. Set @p error to @p{EMFILE}.
 *    4. Otherwise: @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03},
 *       @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}
 *       1. Call @p jet_shm_open() with the arguments @p block,
 *          @p{flags_of((unsigned int) oflag)},
 *          @p{(uint32_t) __libc_file_mode(mode)} and the address of @p status,
 *          and store the result in @p error.
 *       2. If @p error is equal to @p 0:
 *          @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03}
 *          1. Set @p descriptor to a descriptor with the @p type
 *             @p{DESCRIPTOR_SHM}, in @p may_write whether @p access_mode is
 *             equal to @p{(unsigned int) O_RDWR}, and the @p object
 *             @p{status.id}.
 *          2. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *             @p descriptor.
 *    5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_06}
 * 6. If @p error is not equal to @p 0: @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}
 *    1. Set @p fildes to @p{__libc_result(error)}.
 * 7. Return @p fildes. @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_01},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_02},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_03},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_04},
 *    @llrref{LLRQ_LIBC_SHM_OPEN_SHM_OPEN_05}
 *
 * @calls
 * - make_block_name()
 * - msection_enter()
 * - `__libc_descriptor_find()`
 * - flags_of()
 * - `__libc_file_mode()`
 * - jet_shm_open()
 * - `__libc_descriptor_set()`
 * - msection_leave()
 * - `__libc_result()`
 */
int shm_open(const char *name, int oflag, mode_t mode)
{
    const unsigned int access_mode =
        (unsigned int) oflag & (unsigned int) O_ACCMODE;
    char block[MAX_NAME_LENGTH];
    int error = make_block_name(name, block);
    int fildes = -1;

    if ((access_mode != (unsigned int) O_RDONLY) &&
        (access_mode != (unsigned int) O_RDWR)) {
        error = EINVAL;
    }
    if (error == 0) {
        msection_enter(&__libc_thread_section);
        fildes = __libc_descriptor_find();
        if (fildes < 0) {
            error = EMFILE;
        } else {
            jet_shm_status_t status;

            error = jet_shm_open(block, flags_of((unsigned int) oflag),
                                 (uint32_t) __libc_file_mode(mode), &status);
            if (error == 0) {
                const __libc_descriptor_t descriptor = {
                    .type = DESCRIPTOR_SHM,
                    .may_write = access_mode == (unsigned int) O_RDWR,
                    .object = status.id
                };

                __libc_descriptor_set(fildes, descriptor);
            }
        }
        msection_leave(&__libc_thread_section);
    }
    if (error != 0) {
        fildes = __libc_result(error);
    }

    return fildes;
}
