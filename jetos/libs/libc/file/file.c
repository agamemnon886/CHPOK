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

// The files that a partition has open.

/**
 * @file
 * The files that a partition has open.
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

// One place for each descriptor.
static __libc_file_t files[OPEN_MAX];

msection_t __libc_change_section = {
    .owner = JET_THREAD_ID_NONE,
    .msection_kernel_flags = 0U
};

/**
 * @funcname __libc_file_reserve
 *
 * @description
 * Takes the lowest descriptor that is free, for a file that open() is going to
 * open. Until __libc_file_set(), no function finds it open. Its critical
 * section is initialized when the number is used for the first time: a thread
 * can still be on its way into it when a later file gets the number.
 *
 * @return The descriptor, or -1 if none is free.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{files, __libc_file_t[], What the library knows of the file of each
 *   descriptor}
 * @endtable
 *
 * @locals
 * @table
 * @row{reserved, const __libc_descriptor_t, What a reserved descriptor is}
 * @row{fildes, int, The descriptor}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}: If a descriptor is free,
 *   @p{__libc_file_reserve()} shall return the lowest one, which no other call
 *   gets then, and which is not open for any function.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01,
 *     LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_02,
 *     LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_03}
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_RESERVE_02}: If none is free,
 *   @p{__libc_file_reserve()} shall return -1.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}: If the result of
 *   @p{__libc_descriptor_find()} is not negative, @p{__libc_file_reserve()}
 *   shall call @p{__libc_descriptor_set()} once with it and a descriptor of the
 *   @p type @p{DESCRIPTOR_RESERVED}, and return it.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_02}: If the result of
 *   @p{__libc_descriptor_find()} is not negative, and @p is_ready of its
 *   element of @p{files} is false, @p{__libc_file_reserve()} shall call
 *   @p msection_init() once with the @p section of the element and set its
 *   @p is_ready to true.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_03}: @p{__libc_file_reserve()}
 *   shall do all this in the critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_04}: If the result of
 *   @p{__libc_descriptor_find()} is negative, @p{__libc_file_reserve()} shall
 *   return it, and change nothing.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_RESERVE_02}
 *
 * @design
 * 1. Set @p reserved to a descriptor with the @p type @p{DESCRIPTOR_RESERVED},
 *    @p may_write @p{false} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_03}
 * 3. Set @p fildes to @p{__libc_descriptor_find()}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_04}
 * 4. If @p fildes is greater than or equal to @p{0}:
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_02}
 *    1. If @p{files[fildes].is_ready} is false:
 *       @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_02}
 *       1. Call @p msection_init() with the address of
 *          @p{files[fildes].section}.
 *       2. Set @p{files[fildes].is_ready} to @p{true}.
 *    2. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *       @p{reserved}. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01}
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_03}
 * 6. Return @p fildes. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_01},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_RESERVE_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_descriptor_find()`
 * - msection_init()
 * - `__libc_descriptor_set()`
 * - msection_leave()
 */
int __libc_file_reserve(void)
{
    const __libc_descriptor_t reserved = {
        .type = DESCRIPTOR_RESERVED, .may_write = false, .object = 0U
    };
    int fildes;

    msection_enter(&__libc_thread_section);
    fildes = __libc_descriptor_find();
    if (fildes >= 0) {
        if (!files[fildes].is_ready) {
            msection_init(&files[fildes].section);
            files[fildes].is_ready = true;
        }
        __libc_descriptor_set(fildes, reserved);
    }
    msection_leave(&__libc_thread_section);

    return fildes;
}

/**
 * @funcname __libc_file_set
 *
 * @description
 * Sets what a reserved descriptor refers to, after the file is open: then other
 * functions find it. If the file could not be opened, the descriptor becomes
 * free again.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor, which __libc_file_reserve() has
 *   given.}
 * @row{descriptor, __libc_descriptor_t, [in] What it refers to: DESCRIPTOR_FREE
 *   as its type for nothing.}
 * @row{device, dev_t, [in] The device of the file, for stat().}
 * @endtable
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{files, __libc_file_t[], What the library knows of the file of each
 *   descriptor}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_SET_01}: @p{__libc_file_set()} shall let
 *   the descriptor @p fildes refer to what @p descriptor says, on the device
 *   @p{device}, with the offset 0.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_FILE_008}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}: In the critical section
 *   @p{__libc_thread_section}, @p{__libc_file_set()} shall set @p device of the
 *   element @p fildes of @p{files} to @p device and its @p offset to 0, and
 *   call @p{__libc_descriptor_set()} once with @p fildes and @p{descriptor}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 * 2. Set @p{files[fildes].device} to @p device.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 * 3. Set @p{files[fildes].offset} to @p 0.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 * 4. Call @p{__libc_descriptor_set()} with the arguments @p fildes and
 *    @p{descriptor}. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_SET_01}
 *
 * @calls
 * - msection_enter()
 * - `__libc_descriptor_set()`
 * - msection_leave()
 */
void __libc_file_set(int fildes, __libc_descriptor_t descriptor, dev_t device)
{
    msection_enter(&__libc_thread_section);
    files[fildes].device = device;
    files[fildes].offset = 0;
    __libc_descriptor_set(fildes, descriptor);
    msection_leave(&__libc_thread_section);
}

/**
 * @funcname is_file
 *
 * @description
 * Tells whether a descriptor refers to a file or a directory: one on a volume,
 * or the root directory.
 *
 * @params
 * @table
 * @row{descriptor, const __libc_descriptor_t *, [in] What the descriptor refers
 *   to.}
 * @endtable
 *
 * @return Whether it is one.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE_IS_FILE_01}: If @p descriptor refers to a file or a
 *   directory, @p is_file() shall return true.
 *   @traced_from{SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE_IS_FILE_01}
 * - @hlrid{HLRQ_LIBC_FILE_IS_FILE_02}: If it refers to something else, or to
 *   nothing, @p is_file() shall return false.
 *   @traced_from{SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE_IS_FILE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE_IS_FILE_01}: If the @p type of @p descriptor is
 *   @p{DESCRIPTOR_FILE} or @p{DESCRIPTOR_ROOT}, @p is_file() shall return true.
 *   @traced_from{HLRQ_LIBC_FILE_IS_FILE_01}
 * - @llrid{LLRQ_LIBC_FILE_IS_FILE_02}: If the @p type is neither
 *   @p{DESCRIPTOR_FILE} nor @p{DESCRIPTOR_ROOT}, @p is_file() shall return
 *   false.
 *   @traced_from{HLRQ_LIBC_FILE_IS_FILE_02}
 *
 * @design
 * 1. Return whether @p{descriptor->type} is equal to @p{DESCRIPTOR_FILE} or
 *    equal to @p{DESCRIPTOR_ROOT}. @llrref{LLRQ_LIBC_FILE_IS_FILE_01},
 *    @llrref{LLRQ_LIBC_FILE_IS_FILE_02}
 *
 * @calls
 * None.
 */
static bool is_file(const __libc_descriptor_t *descriptor)
{
    return (descriptor->type == DESCRIPTOR_FILE) ||
           (descriptor->type == DESCRIPTOR_ROOT);
}

/**
 * @funcname __libc_file_begin
 *
 * @description
 * Begins a call that uses the open file of a descriptor. Until
 * __libc_file_end(), the calling thread is in the critical section of the file:
 * no other thread moves its offset or closes it meanwhile. A thread that waits
 * for the section lends its processor time to the one that is in it.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor, which may be any number.}
 * @row{descriptor, __libc_descriptor_t *, [out] What it refers to.}
 * @endtable
 *
 * @return What the library knows of the file, or NULL if the descriptor refers
 *         to no file.
 *
 * @globals
 * @table
 * @row{files, __libc_file_t[], What the library knows of the file of each
 *   descriptor}
 * @endtable
 *
 * @locals
 * @table
 * @row{file, __libc_file_t *, The element of files for the descriptor, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}: If @p fildes refers to an open
 *   file or directory, @p{__libc_file_begin()} shall store what it refers to at
 *   @p{descriptor}, and return what the library knows of the file, which no
 *   other thread can use before @p{__libc_file_end()}.
 *   @traced_from{SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01,
 *     LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_02}
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_02}: If it refers to something
 *   else, or to nothing, @p{__libc_file_begin()} shall store that at
 *   @p descriptor and return NULL.
 *   @traced_from{SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03}
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03}: If another thread closes the
 *   file while the calling thread waits for it, @p{__libc_file_begin()} shall
 *   store at @p descriptor that the descriptor is not open, and return NULL.
 *   @traced_from{SRQ_LIBC_FILE_010, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}: If @p is_file() is true for
 *   the result of @p{__libc_descriptor_get()}, @p{__libc_file_begin()} shall
 *   enter the critical section @p section of the element @p fildes of
 *   @p{files}, and store the result of a second call of
 *   @p{__libc_descriptor_get()} at @p{descriptor}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_02}: If @p is_file() is true for
 *   the second result, too, @p{__libc_file_begin()} shall return the address of
 *   the element, without leaving the section.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03}: If @p is_file() is false for
 *   the first result of @p{__libc_descriptor_get()}, @p{__libc_file_begin()}
 *   shall store it at @p descriptor and return NULL without entering a section.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_02}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_04}: If @p is_file() is true for
 *   the first result and false for the second one, @p{__libc_file_begin()}
 *   shall leave the section, set @p type at @p descriptor to
 *   @p{DESCRIPTOR_FREE} and return NULL.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03}
 *
 * @design
 * 1. Set @p file to @p NULL. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03}
 * 2. Set @p{*descriptor} to @p{__libc_descriptor_get(fildes)}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03}
 * 3. If @p{is_file(descriptor)} is true:
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_02},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_04}
 *    1. Set @p file to the address of @p{files[fildes]}.
 *       @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}
 *    2. Call @p msection_enter() with the address of @p{file->section}.
 *       @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}
 *    3. Set @p{*descriptor} to @p{__libc_descriptor_get(fildes)}.
 *       @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_01}
 *    4. If @p{is_file(descriptor)} is false:
 *       @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_04}
 *       1. Call @p msection_leave() with the address of @p{file->section}.
 *       2. Set @p file to @p NULL.
 *       3. Set @p{descriptor->type} to @p{DESCRIPTOR_FREE}.
 * 4. Return @p file. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_02},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_03},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_BEGIN_04}
 *
 * @calls
 * - `__libc_descriptor_get()`
 * - is_file()
 * - msection_enter()
 * - msection_leave()
 */
__libc_file_t *__libc_file_begin(int fildes, __libc_descriptor_t *descriptor)
{
    __libc_file_t *file = NULL;

    *descriptor = __libc_descriptor_get(fildes);
    if (is_file(descriptor)) {
        file = &files[fildes];
        msection_enter(&file->section);
        *descriptor = __libc_descriptor_get(fildes);
        if (!is_file(descriptor)) {
            // Another thread has closed it just before.
            msection_leave(&file->section);
            file = NULL;
            descriptor->type = DESCRIPTOR_FREE;
        }
    }

    return file;
}

/**
 * @funcname __libc_file_end
 *
 * @description
 * Ends what __libc_file_begin() has begun.
 *
 * @params
 * @table
 * @row{file, __libc_file_t *, [in,out] What __libc_file_begin() has returned.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_END_01}: @p{__libc_file_end()} shall let
 *   other threads use the file.
 *   @traced_from{SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_END_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_END_01}: @p{__libc_file_end()} shall call
 *   @p msection_leave() once with the @p section of @p{file}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_END_01}
 *
 * @design
 * 1. Call @p msection_leave() with the address of @p{file->section}.
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_END_01}
 *
 * @calls
 * - msection_leave()
 */
void __libc_file_end(__libc_file_t *file)
{
    msection_leave(&file->section);
}

/**
 * @funcname __libc_file_refuse
 *
 * @description
 * Gives the error number of a function for files that can do nothing with a
 * descriptor. The descriptor of a message queue is none for these functions, as
 * if it were not open.
 *
 * @params
 * @table
 * @row{descriptor, const __libc_descriptor_t *, [in] What the descriptor refers
 *   to.}
 * @row{error, int, [in] The error number if it is open.}
 * @endtable
 *
 * @return EBADF, or error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_REFUSE_01}: If @p descriptor is not open,
 *   or is that of a message queue, @p{__libc_file_refuse()} shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_FILE_013, SRQ_LIBC_FILE_014}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_01}
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_REFUSE_02}: If @p descriptor refers to
 *   something else, @p{__libc_file_refuse()} shall return @p{error}.
 *   @traced_from{SRQ_LIBC_FILE_002, SRQ_LIBC_FILE_013, SRQ_LIBC_FILE_014}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_01}: If the @p type of
 *   @p descriptor is @p{DESCRIPTOR_FREE} or @p{DESCRIPTOR_QUEUE},
 *   @p{__libc_file_refuse()} shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_REFUSE_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_02}: If the @p type is neither
 *   @p{DESCRIPTOR_FREE} nor @p{DESCRIPTOR_QUEUE}, @p{__libc_file_refuse()}
 *   shall return @p{error}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_REFUSE_02}
 *
 * @design
 * 1. Set @p result to @p error. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_02}
 * 2. If @p{descriptor->type} is equal to @p{DESCRIPTOR_FREE} or equal to
 *    @p{DESCRIPTOR_QUEUE}: @llrref{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_01}
 *    1. Set @p result to @p{EBADF}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_01},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_REFUSE_02}
 *
 * @calls
 * None.
 */
int __libc_file_refuse(const __libc_descriptor_t *descriptor, int error)
{
    int result = error;

    if ((descriptor->type == DESCRIPTOR_FREE) ||
        (descriptor->type == DESCRIPTOR_QUEUE)) {
        // The descriptor of a message queue is none for these functions.
        result = EBADF;
    }

    return result;
}

/**
 * @funcname __libc_file_error
 *
 * @description
 * Makes the error number of a function of the library of that of a system call
 * for files. The kernel has one of its own for a path whose directory was
 * removed while it looked for the file: for an application, there is no such
 * file.
 *
 * @params
 * @table
 * @row{error, int32_t, [in] The result of the system call.}
 * @endtable
 *
 * @return The error number, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_ERROR_01}: If somebody has removed a
 *   directory of the path during the system call, @p{__libc_file_error()} shall
 *   return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_030, SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_01}
 * - @hlrid{HLRQ_LIBC_FILE___LIBC_FILE_ERROR_02}: For any other result of the
 *   system call, @p{__libc_file_error()} shall return this result.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_01}: If @p error is @p{ESTALE},
 *   @p{__libc_file_error()} shall return @p{ENOENT}.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_ERROR_01}
 * - @llrid{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_02}: If @p error is not @p{ESTALE},
 *   @p{__libc_file_error()} shall return it.
 *   @traced_from{HLRQ_LIBC_FILE___LIBC_FILE_ERROR_02}
 *
 * @design
 * 1. Set @p result to @p error. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_02}
 * 2. If @p error is equal to @p{ESTALE}:
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_01}
 *    1. Set @p result to @p{ENOENT}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_01},
 *    @llrref{LLRQ_LIBC_FILE___LIBC_FILE_ERROR_02}
 *
 * @calls
 * None.
 */
int __libc_file_error(int32_t error)
{
    int result = error;

    if (error == ESTALE) {
        // Somebody has removed a directory of the path meanwhile.
        result = ENOENT;
    }

    return result;
}
